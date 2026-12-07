#!/usr/bin/env python3
"""Generate a clangd compilation database for the Classic Mac OS target.

The Makefile owns the include paths; this script only turns them into JSON.
The generated file lives under build/ and is intentionally git-ignored so
local Retro68/SDL paths never end up in the repository.
"""

from __future__ import annotations

import argparse
import json
import os
import shlex
import sys


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="clang", help="compiler shown to clangd")
    parser.add_argument(
        "--flags-file",
        required=True,
        help="file containing one compiler flag per line",
    )
    parser.add_argument("--output", required=True, help="compile_commands.json path")
    parser.add_argument("sources", nargs="+", help="C source files to include")
    return parser.parse_args()


def read_flags(path: str) -> list[str]:
    flags: list[str] = []
    with open(path, "r", encoding="utf-8") as handle:
        for line in handle:
            line = line.rstrip("\n")
            if line:
                flags.append(line)
    return flags


def main() -> int:
    args = parse_args()

    flags = read_flags(args.flags_file)
    root = os.path.abspath(os.getcwd())

    entries = []
    for source in args.sources:
        source = os.path.abspath(source)
        if not os.path.isfile(source):
            continue
        argv = [args.cc, *flags, "-c", source, "-o", os.devnull]
        entries.append(
            {
                "directory": root,
                "file": source,
                "arguments": argv,
                "command": shlex.join(argv),
            }
        )

    output = os.path.abspath(args.output)
    os.makedirs(os.path.dirname(output), exist_ok=True)
    with open(output, "w", encoding="utf-8") as handle:
        json.dump(entries, handle, indent=2)
        handle.write("\n")

    print(f"wrote {len(entries)} entries to {os.path.relpath(output, root)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
