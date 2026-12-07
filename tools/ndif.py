import argparse
import os
import struct
import sys
from pathlib import Path

import macbinary

SECTOR = 512
CHUNK_SECTORS = 0x800
BCEM_VERSION = 10
KIND_COPY = 2
KIND_END = 0xFF
FILE_TYPE = b"dimg"
CREATOR = b"ddsk"
STR_ID = -16396


def volume_name(name):
    raw = name.encode("mac_roman")
    if not 1 <= len(raw) <= 27:
        raise ValueError(f"{name!r}: volume name must be 1 to 27 bytes")
    if b":" in raw:
        raise ValueError(f"{name!r}: volume name cannot contain ':'")
    return raw


def bcem(name, sectors, chunk_sectors=CHUNK_SECTORS):
    raw = volume_name(name)
    if sectors <= 0:
        raise ValueError("empty volume")
    if sectors >= 1 << 24:
        raise ValueError("volume does not fit the 24-bit sector field")
    step = sectors if chunk_sectors is None else chunk_sectors
    if step <= 0:
        raise ValueError("chunk size must be positive")

    chunks = []
    first = 0
    while first < sectors:
        count = min(step, sectors - first)
        chunks.append(struct.pack(">I", first)[1:] + bytes([KIND_COPY])
                      + struct.pack(">II", first * SECTOR, count * SECTOR))
        first += count
    chunks.append(struct.pack(">I", sectors)[1:] + bytes([KIND_END])
                  + struct.pack(">II", sectors * SECTOR, 0))

    header = struct.pack(">HH", BCEM_VERSION, 0)
    header += bytes([len(raw)]) + raw.ljust(63, b"\0")
    header += struct.pack(">I", sectors)
    return header.ljust(0x7C, b"\0") + struct.pack(">I", len(chunks)) + b"".join(chunks)


def resource_fork(resources):
    by_type = {}
    for res_type, res_id, name, data in resources:
        by_type.setdefault(res_type, []).append((res_id, name, data))

    data_area = bytearray()
    names = bytearray()
    references = bytearray()
    type_list = bytearray(struct.pack(">H", len(by_type) - 1))
    reference_base = 2 + 8 * len(by_type)

    for res_type, entries in by_type.items():
        type_list += res_type + struct.pack(">HH", len(entries) - 1,
                                            reference_base + len(references))
        for res_id, name, data in entries:
            name_offset = 0xFFFF
            if name is not None:
                name_offset = len(names)
                names += bytes([len(name)]) + name
            references += struct.pack(">hH", res_id, name_offset)
            references += b"\0" + len(data_area).to_bytes(3, "big")
            references += bytes(4)
            data_area += struct.pack(">I", len(data)) + data

    type_list += references
    data_offset = 256
    map_offset = data_offset + len(data_area)
    map_length = 28 + len(type_list) + len(names)
    fork_header = struct.pack(">IIII", data_offset, map_offset, len(data_area), map_length)
    resource_map = (fork_header + struct.pack(">IHH", 0, 0, 0)
                    + struct.pack(">HH", 28, 28 + len(type_list))
                    + type_list + names)
    return fork_header + bytes(data_offset - 16) + data_area + resource_map


def ndif_resource_fork(name, sectors, chunk_sectors=CHUNK_SECTORS):
    return resource_fork([
        (b"bcem", 128, volume_name(name), bcem(name, sectors, chunk_sectors)),
        (b"STR ", STR_ID, None, b"\x09Disk Copy"),
    ])


def read_macbinary(path):
    with open(path, "rb") as f:
        header = f.read(128)
        if len(header) != 128:
            raise ValueError(f"{path}: short macbinary header")
        data_size, rsrc_size = struct.unpack(">II", header[83:91])
        f.seek(128 + (data_size + 127) // 128 * 128)
        rsrc = f.read(rsrc_size)
    if len(rsrc) != rsrc_size:
        raise ValueError(f"{path}: short resource fork")
    return header, data_size, rsrc


def resource_by_type(fork, want):
    data_offset, map_offset, data_length, map_length = struct.unpack(">IIII", fork[:16])
    if map_offset + map_length > len(fork):
        raise ValueError("resource map past end of fork")
    type_list_offset = map_offset + struct.unpack(">H", fork[map_offset + 24:map_offset + 26])[0]
    count = struct.unpack(">H", fork[type_list_offset:type_list_offset + 2])[0] + 1
    for i in range(count):
        entry = type_list_offset + 2 + i * 8
        if fork[entry:entry + 4] != want:
            continue
        ref_offset = type_list_offset + struct.unpack(">H", fork[entry + 6:entry + 8])[0]
        res_id = struct.unpack(">h", fork[ref_offset:ref_offset + 2])[0]
        res_offset = data_offset + int.from_bytes(fork[ref_offset + 5:ref_offset + 8], "big")
        res_length = struct.unpack(">I", fork[res_offset:res_offset + 4])[0]
        body = fork[res_offset + 4:res_offset + 4 + res_length]
        if len(body) != res_length:
            raise ValueError(f"{want!r}: short resource data")
        return res_id, body
    raise ValueError(f"{want!r}: resource missing")


def check_image(path, data_size, sectors):
    header, got_data, rsrc = read_macbinary(path)
    if header[65:69] != FILE_TYPE or header[69:73] != CREATOR:
        raise ValueError(f"{path}: wrong type or creator")
    if got_data != data_size:
        raise ValueError(f"{path}: data fork is {got_data} bytes, not {data_size}")
    res_id, body = resource_by_type(rsrc, b"bcem")
    if res_id != 128:
        raise ValueError(f"{path}: bcem id is {res_id}, not 128")
    if struct.unpack(">H", body[:2])[0] != BCEM_VERSION:
        raise ValueError(f"{path}: bcem version mismatch")
    got_sectors = struct.unpack(">I", body[0x44:0x48])[0]
    if got_sectors != sectors:
        raise ValueError(f"{path}: bcem has {got_sectors} sectors, not {sectors}")
    res_id, body = resource_by_type(rsrc, b"STR ")
    if res_id != STR_ID:
        raise ValueError(f"{path}: str id is {res_id}, not {STR_ID}")


def write_image(image_path, out_path, name, chunk_sectors=CHUNK_SECTORS):
    image = Path(image_path)
    out = Path(out_path)
    size = image.stat().st_size
    if size == 0 or size % SECTOR:
        raise ValueError(f"{image}: size is not a whole number of 512-byte sectors")
    sectors = size // SECTOR
    rsrc = ndif_resource_fork(name, sectors, chunk_sectors)

    out.parent.mkdir(parents=True, exist_ok=True)
    partial = out.with_name(out.name + ".partial")
    try:
        macbinary.encode_macbinary(str(image), str(partial), FILE_TYPE, CREATOR,
                                   flags=0, rsrc=rsrc, name=out.name)
        check_image(partial, size, sectors)
        os.replace(partial, out)
    finally:
        if partial.exists():
            partial.unlink()
    print(f"{out}: {size} bytes, {sectors} sectors")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--image", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--chunk-sectors", type=lambda s: int(s, 0), default=CHUNK_SECTORS)
    args = ap.parse_args()
    try:
        write_image(args.image, args.out, args.name, args.chunk_sectors)
    except (OSError, ValueError) as exc:
        print(f"ndif.py: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
