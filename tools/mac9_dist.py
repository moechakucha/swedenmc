#!/usr/bin/env python3
import argparse
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

ASSET_EXTS = {".png", ".txt", ".lang"}
VOLUME = "SwedenMC"
FOLDER = "SwedenMC"


def run(cmd, env, check=True):
    p = subprocess.run([str(c) for c in cmd], env=env, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, text=True)
    if check and p.returncode != 0:
        raise SystemExit(f"{Path(str(cmd[0])).name} failed: {p.stderr.strip() or p.stdout.strip()}")
    return p


def hfs_rel(path):
    return ":" + str(path).replace("/", ":")


def validate_hfs(path):
    for part in PurePosixPath(path).parts:
        if not 1 <= len(part) <= 31 or ":" in part:
            raise SystemExit(f"not hfs-safe: {path}")


def extract(jar, stage):
    stage.mkdir(parents=True, exist_ok=True)
    for child in stage.iterdir():
        if child.is_dir():
            shutil.rmtree(child)
        else:
            child.unlink()

    files = []
    with zipfile.ZipFile(jar) as z:
        for info in z.infolist():
            if info.is_dir():
                continue
            name = info.filename
            if PurePosixPath(name).suffix.lower() not in ASSET_EXTS:
                continue
            if name.startswith("META-INF/"):
                continue
            validate_hfs(name)
            dest = stage / name
            dest.parent.mkdir(parents=True, exist_ok=True)
            with z.open(info) as src, open(dest, "wb") as out:
                shutil.copyfileobj(src, out)
            files.append(name)

    if not files:
        raise SystemExit(f"no assets found in {jar}")
    return sorted(files)


def build_image(app, jar, stage, out, hfsutils, size_mb):
    hformat = hfsutils / "hformat"
    hmount = hfsutils / "hmount"
    humount = hfsutils / "humount"
    hmkdir = hfsutils / "hmkdir"
    hcopy = hfsutils / "hcopy"
    hls = hfsutils / "hls"

    for tool in (hformat, hmount, humount, hmkdir, hcopy, hls):
        if not tool.exists():
            raise SystemExit(f"missing hfsutils tool: {tool}")

    files = extract(jar, stage)
    dirs = sorted({str(PurePosixPath(f).parent) for f in files if str(PurePosixPath(f).parent) != "."},
                  key=lambda p: (len(PurePosixPath(p).parts), p))

    out.parent.mkdir(parents=True, exist_ok=True)
    if out.exists():
        out.unlink()
    with open(out, "wb") as f:
        f.truncate(size_mb * 1024 * 1024)

    home = tempfile.mkdtemp(prefix="mac9-hfs-")
    env = os.environ.copy()
    env["HOME"] = home
    mounted = False
    try:
        run([hformat, "-f", "-l", VOLUME, out], env)
        run([hmount, out], env)
        mounted = True

        run([hmkdir, hfs_rel(FOLDER)], env)
        run([hcopy, "-m", app, hfs_rel(f"{FOLDER}/{FOLDER}")], env)

        for d in dirs:
            run([hmkdir, hfs_rel(f"{FOLDER}/{d}")], env)
        for name in files:
            src = stage / name
            dst = hfs_rel(f"{FOLDER}/{name}")
            run([hcopy, "-r", src, dst], env)
        for d in ("saves", "texturepacks", "screenshots"):
            run([hmkdir, hfs_rel(f"{FOLDER}/{d}")], env)

        run([humount], env)
        mounted = False

        run([hmount, out], env)
        mounted = True
        root = run([hls, "-l", hfs_rel(FOLDER)], env).stdout
        root_names = {line.split()[-1] for line in root.splitlines() if line.strip()}
        expected = {FOLDER, "terrain.png", "gui", "saves", "texturepacks", "screenshots"}
        missing = expected - root_names
        if missing:
            raise SystemExit(f"image missing: {', '.join(sorted(missing))}")

        expected_dirs = {}
        for name in files:
            rel_dir = str(PurePosixPath(name).parent)
            expected_dirs.setdefault(rel_dir, set()).add(PurePosixPath(name).name)
        for rel_dir, names in expected_dirs.items():
            if rel_dir == ".":
                continue
            listing = run([hls, "-l", hfs_rel(f"{FOLDER}/{rel_dir}")], env).stdout
            got = {line.split()[-1] for line in listing.splitlines() if line.strip()}
            missing = names - got
            if missing:
                raise SystemExit(f"image missing in {rel_dir}: {', '.join(sorted(missing))}")
    finally:
        if mounted:
            run([humount], env, check=False)
        shutil.rmtree(home, ignore_errors=True)

    print(f"{out}: {len(files)} assets, {size_mb} MB")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--app", required=True)
    ap.add_argument("--jar", required=True)
    ap.add_argument("--stage", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--hfsutils", required=True)
    ap.add_argument("--size-mb", type=int, default=8)
    args = ap.parse_args()

    build_image(Path(args.app), Path(args.jar), Path(args.stage), Path(args.out),
                Path(args.hfsutils), args.size_mb)
    return 0


if __name__ == "__main__":
    sys.exit(main())
