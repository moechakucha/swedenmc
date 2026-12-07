import argparse
import ctypes
import os
import struct
import sys
import time

BLOCK = 128


def read_xattr(path, name):
    getxattr = getattr(os, "getxattr", None)
    if getxattr is not None:
        try:
            return getxattr(path, name)
        except OSError:
            return None

    libc = ctypes.CDLL(None, use_errno=True)
    getxattr = libc.getxattr
    getxattr.restype = ctypes.c_ssize_t
    getxattr.argtypes = [
        ctypes.c_char_p,
        ctypes.c_char_p,
        ctypes.c_void_p,
        ctypes.c_size_t,
        ctypes.c_uint32,
        ctypes.c_int,
    ]
    p = path.encode()
    n = name.encode()
    size = getxattr(p, n, None, 0, 0, 0)
    if size < 0:
        return None
    buf = ctypes.create_string_buffer(size)
    got = getxattr(p, n, buf, size, 0, 0)
    if got < 0:
        return None
    return buf.raw[:got]


def crc_macb(data):
    crc = 0
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def encode_macbinary(src, dst, ftype=None, creator=None, flags=None, rsrc=None, name=None):
    fi = read_xattr(src, "com.apple.FinderInfo") or b""
    if ftype is None:
        ftype = fi[0:4] if len(fi) >= 8 else b"APPL"
    if creator is None:
        creator = fi[4:8] if len(fi) >= 8 else b"SWMC"
    if flags is None:
        flags = fi[8] if len(fi) >= 9 else 0
    if rsrc is None:
        rsrc = read_xattr(src, "com.apple.ResourceFork") or b""

    ftype = bytes(ftype)
    creator = bytes(creator)
    rsrc = bytes(rsrc)
    if len(ftype) != 4 or len(creator) != 4:
        raise ValueError("type and creator must be 4 bytes")

    data_size = os.path.getsize(src)
    if name is None:
        name = os.path.basename(dst)
    if name.lower().endswith(".bin"):
        name = name[:-4]
    raw = name.encode("mac_roman", "replace")[:63]

    hdr = bytearray(BLOCK)
    hdr[0] = 0
    hdr[1] = len(raw)
    hdr[2:2 + len(raw)] = raw
    hdr[65:69] = ftype
    hdr[69:73] = creator
    hdr[73] = flags & 0xFF
    hdr[83:87] = struct.pack(">I", data_size)
    hdr[87:91] = struct.pack(">I", len(rsrc))
    now = int(time.mktime(time.localtime())) + 2082844800
    hdr[91:95] = struct.pack(">I", now)
    hdr[95:99] = struct.pack(">I", now)
    hdr[99:101] = struct.pack(">H", 0)
    hdr[122] = 129
    hdr[123] = 129
    hdr[124:126] = struct.pack(">H", crc_macb(hdr[:124]))

    with open(dst, "wb") as out:
        out.write(hdr)
        with open(src, "rb") as stream:
            left = data_size
            while left:
                block = stream.read(min(1 << 20, left))
                if not block:
                    raise OSError(f"{src}: unexpected end of file")
                out.write(block)
                left -= len(block)
        out.write(b"\0" * (-data_size % BLOCK))
        out.write(rsrc)
        out.write(b"\0" * (-len(rsrc) % BLOCK))
    return data_size, len(rsrc)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("dst")
    ap.add_argument("--type", default=None)
    ap.add_argument("--creator", default=None)
    ap.add_argument("--flags", type=lambda s: int(s, 0), default=None)
    ap.add_argument("--rsrc", default=None)
    args = ap.parse_args()

    rsrc = None
    if args.rsrc is not None:
        with open(args.rsrc, "rb") as f:
            rsrc = f.read()
    try:
        data_size, rsrc_size = encode_macbinary(
            args.src, args.dst,
            None if args.type is None else args.type.encode("mac_roman"),
            None if args.creator is None else args.creator.encode("mac_roman"),
            args.flags, rsrc)
    except (OSError, ValueError) as exc:
        print(f"macbinary.py: {exc}", file=sys.stderr)
        return 1
    print(f"{args.dst}: {data_size} data, {rsrc_size} resource")
    return 0


if __name__ == "__main__":
    sys.exit(main())
