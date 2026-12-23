#!/usr/bin/env python3
"""Checks that the player's state is changed only by the code that owns it.

Everybody may read `hero`. Outside the files below, use the functions of Hero (money, health, weapons), Police (wanted level) or Player (place and pose).
This is a text search: it does not see changes made through a pointer or a reference with another name.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HERO = "src/07a_shared_state/02_hero.inc"
OWNERS = {"heat": ("src/12_police.inc", "src/14a_police_actions/")}  # field: who may change it
PLAYER = ("src/14_player/",)  # everything else

OP = r"\s*(?:=(?!=)|[-+*/|&^]=|<<=|>>=|\+\+|--)"
FIELD = r"\bhero\.(\w+)(?:\[[^]]*\])?(?:\.\w+)?"
CHANGE = re.compile(rf"{FIELD}{OP}|(?:\+\+|--){FIELD}|(?:^|[;{{}})])\s*hero(){OP}|&\s*\w+\s*=\s*hero(?:\.(\w+))?\s*;|&hero\b(?:\.(\w+))?", re.M)
NOISE = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*')


def main():
    bad = 0
    for f in [ROOT / "gridlock.cpp", *sorted((ROOT / "src").rglob("*.inc"))]:
        name = f.relative_to(ROOT).as_posix()
        if name == HERO:
            continue
        text = NOISE.sub(lambda m: '""' if m[0][0] == '"' else "", f.read_text(encoding="utf-8"))
        for m in CHANGE.finditer(text):
            field = next((g for g in m.groups() if g), "")
            if not name.startswith(OWNERS.get(field, PLAYER)):
                line = text.count("\n", 0, m.start()) + 1
                print(f"{name}:{line}: changes hero{'.' + field if field else ''} directly: {m[0].strip()}")
                bad += 1
    if bad:
        print(f"ownership: {bad} direct changes to the player's state; see the top of tests/ownership.py")
        return 1
    print("ownership: ok")
    return 0


sys.exit(main())
