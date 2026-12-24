#!/usr/bin/env python3
"""Checks that the player's state is changed only by the code that owns it, and that gameplay does not reach for replays, cameras or the renderer.

Everybody may read `gSeat->hero`. Outside the files below, use the functions of Hero (money, health, weapons), Police (wanted level) or Player (place and pose).
Gameplay (SIM below) must not mention the recorder, the replay or the cameras: gPast and gSeat->viewer hold what it may know.
Nor may it draw: that is done in src/18a_drawing/. Only the files that model cars and bikes (ART) may build meshes.
Nobody may compare a driver, or whoever did something, with a bare number: every player has one of their own (DriverKind, isPlayer, isOther).
This is a text search: it does not see changes made through a pointer or a reference with another name.
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HERO = "src/snapshot/04_hero.inc"
OWNERS = {"heat": ("src/12_police.inc", "src/14a_police_actions/")}  # field: who may change it
SIM = ("src/core/", "src/city/", "src/snapshot/", "src/07", "src/09_", "src/10_", "src/11", "src/12_", "src/13_", "src/14", "src/15a_", "src/16_", "src/17_", "src/18_")
VIEW = re.compile(r"\b(recd|replay|cam|mcam)\.\w")
ART = ("src/07_vehicles/", "src/07b_bikes/")
RENDERER = re.compile(r"(?<![\w.])(R)\.\w")
MESHES = re.compile(r"\b(GpuMesh|Mesh|MB|View)\b")
PLAYER = ("src/14_player/",)  # everything else

WHO = re.compile(r"\b(?:driver|drv|by|blame)\s*(?:(?:==|!=|>|<=)\s*0\b|(?:==|!=|<|<=|>|>=)\s*(?:-?[1-9]|DR_PLAYER\b))")  # >= 0 and < 0 ask if there is anybody
BARE = re.compile(r"gEvents\.push\([^;]*,\s*-(?:[2-9]|1\d)\s*,")  # -1 is nobody; a player on foot is gSeat->ped()

OP = r"\s*(?:=(?!=)|[-+*/|&^]=|<<=|>>=|\+\+|--)"
FIELD = r"\bhero\.(\w+)(?:\[[^]]*\])?(?:\.\w+)?"
PATH = r"(?:\w+(?:\[[^]]*\])?(?:\.|->))?"  # gSeat-> or gSeats[i].
CHANGE = re.compile(
    rf"{FIELD}{OP}|(?:\+\+|--){PATH}{FIELD}|(?:^|[;{{}})])\s*{PATH}hero(){OP}|&\s*\w+\s*=\s*{PATH}hero(?:\.(\w+))?\s*;|&{PATH}hero\b(?:\.(\w+))?", re.M)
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
            if not field and name.startswith(("src/06_people/", "src/22a_session/01_")):
                continue  # Look::hero: whether an outfit is that of the player
            if not name.startswith(OWNERS.get(field, PLAYER)):
                line = text.count("\n", 0, m.start()) + 1
                print(f"{name}:{line}: changes hero{'.' + field if field else ''} directly: {m[0].strip()}")
                bad += 1
        for m in WHO.finditer(text) if name != "src/snapshot/02_vehicles.inc" else ():
            line = text.count("\n", 0, m.start()) + 1
            print(f"{name}:{line}: compares with a bare number or with the first player only: {m[0]}")
            bad += 1
        for m in BARE.finditer(text):
            line = text.count("\n", 0, m.start()) + 1
            print(f"{name}:{line}: an event with a bare number for a player on foot; use gSeat->ped()")
            bad += 1
        if name.startswith(SIM):
            for m in VIEW.finditer(text):
                line = text.count("\n", 0, m.start()) + 1
                print(f"{name}:{line}: gameplay uses {m[1]}; see gPast and gSeat->viewer")
                bad += 1
            for m in [*RENDERER.finditer(text), *([] if name.startswith(ART) else MESHES.finditer(text))]:
                line = text.count("\n", 0, m.start()) + 1
                print(f"{name}:{line}: gameplay draws, using {m[1]}; see src/18a_drawing/")
                bad += 1
    if bad:
        print(f"ownership: {bad} problems; see the top of tests/ownership.py")
        return 1
    print("ownership: ok")
    return 0


sys.exit(main())
