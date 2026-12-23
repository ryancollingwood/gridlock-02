#!/usr/bin/env python3
"""Rewrites names that used to be globals of the only player to their place in the seat whose turn it is: hero -> gSeat->hero.

    tools/seats.py            changes src/, gridlock.cpp and tests/harness.cpp
    tools/seats.py --check    only lists what it would change; exits with 1 if there is anything

Safe to run again. To merge a branch made before a name moved: merge, keep that branch's side where a line was only renamed here, then run this.
Strings and comments are left alone, and so are members of other things (look.hero).
"""
import pathlib
import re
import sys

NAMES = ("hero",)  # add a name when its global moves into struct Seat
SEAT = "src/snapshot/04a_seat.inc"

ROOT = pathlib.Path(__file__).resolve().parent.parent
SKIP = r'R"(?P<tag>\w*)\(.*?\)(?P=tag)"|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'|//[^\n]*'
USE = re.compile(rf"(?P<skip>{SKIP})|(?<![\w.])(?<!->)(?P<name>{'|'.join(NAMES)})\b(?=\s*[.;,)&=\]])", re.S)
OWN = {"src/06_people/01_skeleton.inc"}  # Look has a member of its own called hero


def main():
    check = "--check" in sys.argv[1:]
    total = 0
    for f in [ROOT / "gridlock.cpp", ROOT / "tests/harness.cpp", *sorted((ROOT / "src").rglob("*.inc"))]:
        name = f.relative_to(ROOT).as_posix()
        if name == SEAT or name in OWN:
            continue
        old = f.read_text(encoding="utf-8")
        new = USE.sub(lambda m: m[0] if m["skip"] else "gSeat->" + m["name"], old)
        if new != old:
            n = new.count("gSeat->") - old.count("gSeat->")
            total += n
            print(f"{name}: {n}")
            if not check:
                f.write_text(new, encoding="utf-8")
    print(f"seats: {total} {'to change' if check else 'changed'}")
    return 1 if check and total else 0


sys.exit(main())
