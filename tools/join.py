#!/usr/bin/env python3
"""Puts the game back together as one file.

    tools/join.py                      the whole game, to standard output
    tools/join.py -o build/gridlock.cpp
    tools/join.py src/05_world.inc     one section with everything it includes

Every line of the form  #include "some/part.inc"  // remark  is replaced by the text of that part, unchanged. The remark is dropped, so it can describe the
part. A header (.h) is put in once, where it is first named, without its #pragma once. Parts are looked up next to the file that names them, as the
compiler does. System headers in <...> stay as they are.
"""
import os
import re
import sys

PART = re.compile(r'^[ \t]*#include "([^"]+\.(?:inc|h))"[ \t]*(//.*)?$')


def join(path, inside=(), seen=None):
    path = os.path.normpath(path)
    seen = set() if seen is None else seen
    if path.endswith(".h"):
        if path in seen:
            return ""
        seen.add(path)
    if path in inside:
        sys.exit(f"join: {path} includes itself")
    try:
        with open(path, encoding="utf-8", newline="") as f:
            text = f.read()
    except OSError as e:
        sys.exit(f"join: {e}" + (f" (named in {inside[-1]})" if inside else ""))
    if not text.endswith("\n"):
        sys.exit(f"join: {path} does not end with a line break")
    out = []
    for line in [l + "\n" for l in text[:-1].split("\n")]:
        m = PART.match(line.rstrip("\n"))
        out.append(join(os.path.join(os.path.dirname(path), m[1]), inside + (path,), seen) if m else "" if line == "#pragma once\n" else line)
    return "".join(out)


def main():
    args = sys.argv[1:]
    to = None
    if "-o" in args:
        i = args.index("-o")
        if i + 1 >= len(args):
            sys.exit(__doc__)
        to = args[i + 1]
        del args[i:i + 2]
    if len(args) > 1 or any(a.startswith("-") for a in args):
        sys.exit(__doc__)
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    text = join(args[0] if args else os.path.join(root, "gridlock.cpp"))
    if to:
        os.makedirs(os.path.dirname(to) or ".", exist_ok=True)
        with open(to, "w", encoding="utf-8", newline="") as f:
            f.write(text)
    else:
        sys.stdout.buffer.write(text.encode("utf-8"))


if __name__ == "__main__":
    main()
