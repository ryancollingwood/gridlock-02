#!/usr/bin/env python3
"""Checks that no file uses something from a layer above its own.

    tests/layers.py            fails if a file does
    tests/layers.py --list     shows the layer of every file, and the names that the check has to skip

LAYERS below says which file is in which layer; the first match counts. A new file needs no entry if its section has one. A layer may use the layers in MAY.
What counts is every type, enum constant, function and global that a file declares outside of braces, and functions of a struct that are defined in a
higher layer than the struct. ALLOWED lists the few exceptions, each with its reason.

This is a text search. A name that a file also gives to a variable, member or parameter of its own cannot be told apart, so it is skipped there; only
global.member is still looked at. tests/ownership.py covers the renderer, the replay and the cameras once more, by another rule.
"""
import collections
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LAYERS = [
    ("core", "core/"),
    ("city", "city/"),
    ("snapshot", "snapshot/"),
    ("net", "net/"),
    ("platform", "platform/"),
    # what people, cars and bikes look like; the rest of 06, 07 and 07b is what the rules know about them
    ("present", "06_people/02_ 06_people/03_ 06_people/04_ 06_people/05_"),
    ("present", " ".join(f"07_vehicles/{n:02}_" for n in range(4, 15))),
    ("present", "07b_bikes/02_ 07b_bikes/03_ 07b_bikes/04_"),
    ("sim", "06_people/ 07_vehicles/ 07a_ 07b_bikes/ 07c_ 07d_ 07e_ 09_ 10_ 11_ 11a_ 11b_ 12_ 13_ 14_ 14a_ 14b_ 14c_ 14d_ 14e_ 14f_ 15a_ 15b_ 16_ 17_ 18_"),
    ("present", "02_ 03_ 04a_ 05_ 08_ 15_ 18a_ 19_ 19a_ 20_ 20a_ 21_"),
    ("app", "21b_ 22_ 22a_ 22b_ 22c_ 22d_ 22e_ 22f_ 22g_ 22h_ 22i_ 22j_ 22k_ 22l_ 22m_ 22n_ 22p_ 22q_ 23_ 23a_ 23b_ 23c_ 24_"),
]
MAY = {
    "core": "core",
    "city": "core city",
    "snapshot": "core snapshot",
    "net": "core snapshot net",
    "platform": "platform",
    "sim": "core city snapshot sim",
    "present": "core city snapshot platform sim present",
    "app": "core city snapshot net platform sim present app",
}
ALLOWED = [  # who, what, why
    ("sim", r"SX_\w+|Sfx", "the list of sounds"),
    ("sim", r"snd(\.(play|at|step))?", "the outbox for sounds: the rules only put something in"),
    ("snapshot", r"Player|Skater|Moments", "named, never looked into: what a seat points to"),
    ("city", r"TileArt", "named, never looked into: how a tile looks"),
    ("city", r"World::(init|stream|prepare|upload|commit|drop|relist|relight|inHand|addTile|listTiles|change|renew|exchange|refar|reland)|Tile::~?Tile", "tiles are built where their geometry is"),
    ("city", r"CityPlan::dealShop", "picks from the painted shop signs"),
]

TEXT = re.compile(r'R"(\w*)\(.*?\)\1"|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'|//[^\n]*', re.S)
WORD = re.compile(r"(?<![\w.])(?<!->)(?<!::)([A-Za-z_]\w*)(?:\s*\.\s*([A-Za-z_]\w*))?")
KEYWORDS = set("struct return else case new delete throw goto operator if for while switch const static inline typename using namespace".split())


def layer(name):
    return next((l for l, starts in LAYERS if name.startswith(tuple(starts.split()))), None)


def section(name):
    return name.split("/")[0].removesuffix(".inc")


objects = set()  # the names that are globals, not functions or types


def declared(text):
    """Names declared at the start of a line: (name, position, is it only announced here?)"""
    for m in re.finditer(r"^(?:static |inline |extern |template <[^\n]*>\s+)*(?:struct|enum|class|union)\s+(\w+)([^;({]*)([;{])", text, re.M):
        yield m[1], m.start(1), m[3] == ";"
    for m in re.finditer(r"^enum\b[^{;]*\{([^}]*)\}", text, re.M):
        for c in re.finditer(r"(?:^|,)\s*([A-Za-z_]\w*)", m[1]):
            yield c[1], m.start(1) + c.start(1), False
    for m in re.finditer(r"^(?!return\b|using\b|typedef\b|struct\b|enum\b)(?:[\w:<>*&,\[\]]+ +)+[*&]*([A-Za-z_]\w*)(?:\[[^\]\n]*\])*\s*([=;({,])", text, re.M):
        if m[1] in KEYWORDS:
            continue
        end = m.end()
        if m[2] == "(":  # a function: is there a body?
            depth = 1
            while depth and end < len(text):
                depth += {"(": 1, ")": -1}.get(text[end], 0)
                end += 1
            yield m[1], m.start(1), text[end:].lstrip().startswith(";")
            continue
        yield m[1], m.start(1), False  # extern counts: it is the promise of that layer
        objects.add(m[1])
        if m[2] in "=,":  # static const float A = 1, B = 2;
            rest = text[m.end(1):].split(";", 1)[0]
            flat, depth = [], 0
            for c in rest:
                depth -= c in ")}]"
                flat.append(c if depth == 0 else " ")
                depth += c in "({["
            for n in re.finditer(r",\s*[*&]*([A-Za-z_]\w*)\s*(?=[=,\[]|$)", "".join(flat)):
                yield n[1], m.end(1) + n.start(1), False


LOCAL = re.compile(r"\b([A-Za-z_]\w*)(?:<[^;(){}]*>)?(?:\s*[*&]+\s*|\s+)([A-Za-z_]\w*)\s*(?=[=;,)({:\[\]])")  # Type name, Type &name
SEVERAL = re.compile(r"\s+(?:(?:static|const|mutable)\s+)*[A-Za-z_][\w:]*(?:<[^;(){}]*>)?[\s*&]+[A-Za-z_]\w*\s*[=,\[{]")  # Type name = 1, other
LATER = re.compile(r",\s*[*&]*([A-Za-z_]\w*)\s*(?=[=;,\[{:]|$)")
NESTED = re.compile(r"\s(?:struct|enum|class)\s+([A-Za-z_]\w*)")


def locals_of(text):
    """Names that a file gives to variables, members, parameters and nested types: all of them, and those that may be members of a struct in several files."""
    every, members = set(), set()
    more = False  # a declaration goes on in the next line
    for line in text.splitlines():
        inner = line.startswith((" ", "}"))
        found = set()
        for m in LOCAL.finditer(line):  # parameters are declared in the first line of a function as well
            if m[1] not in KEYWORDS - {"const"} and (inner or m.start() > line.find("(") >= 0):
                found.add(m[2])
        first = SEVERAL.match(line)
        if inner and (more or (first and line.split()[0] not in KEYWORDS - {"const", "static"})):
            found |= {m[1] for m in LATER.finditer(line)}
            more = not line.rstrip().endswith((";", "{", "}"))
        else:
            more = False
        found |= {m[1] for m in NESTED.finditer(line)}
        every |= found
        if re.match(r"  \S", line):
            members |= found
    return every, members


def allowed(who, what):
    return any(who == a and re.fullmatch(b, what) for a, b, _ in ALLOWED)


def main():
    root = ROOT / "src"
    bad = []
    texts = {}
    for f in sorted(root.rglob("*.inc")):
        name = f.relative_to(root).as_posix()
        raw = f.read_text(encoding="utf-8")
        if all(l.startswith('#include "') for l in raw.splitlines() if l.strip()):
            continue  # only lists its parts
        text = TEXT.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), raw)
        if layer(name) is None:
            bad.append(f"{name}: say in LAYERS in tests/layers.py which layer it is in")
            continue
        texts[name] = re.sub(r"\btemplate <[^\n<>]*>", lambda m: " " * len(m[0]), text)

    home = collections.defaultdict(lambda: ([], []))  # name: files that define it, files that only announce it
    for name, text in texts.items():
        for what, _, announced in declared(text):
            home[what][announced].append(name)
    own = collections.defaultdict(set)
    for name, text in texts.items():
        every, members = locals_of(text)
        own[name] |= every
        own[section(name)] |= members
    for name, text in texts.items():  # Traffic::step in one file knows the members that struct Traffic has in another
        for struct in set(re.findall(r"^(?:[\w:<>*&]+ +)*[*&]*(\w+)::~?\w+\(", text, re.M)) & set(home):
            for f in home[struct][0]:
                own[name] |= locals_of(texts[f])[1]

    whole = collections.defaultdict(str)
    for name, text in texts.items():
        whole[section(name)] += text

    def above(who, what):
        """The file in a higher layer that what comes from, or None."""
        files = home[what][0] or home[what][1]
        return None if any(layer(f) in MAY[who].split() for f in files) else min(files, key=lambda f: list(MAY).index(layer(f)))

    def line(text, at):
        return text.count("\n", 0, at) + 1

    skipped = collections.defaultdict(set)
    for name, text in texts.items():
        who = layer(name)
        for m in WORD.finditer(text):
            if m[1] not in home:
                continue
            source = above(who, m[1])
            if source is None or allowed(who, f"{m[1]}.{m[2]}" if m[2] else m[1]):
                continue
            member = m[1] in objects and m[2] and len(m[2]) > 2 and re.search(rf"\b{m[2]}\b", whole[section(source)])
            if m[1] in own[name] | own[section(name)] and not member:
                skipped[name].add(f"{m[1]} ({source})")
                continue
            bad.append(f"{name}:{line(text, m.start())}: {who} uses {m[1]}, which is in {layer(source)}: {source}")
        for m in re.finditer(r"^(?:[\w:<>*&]+ +)*[*&]*(\w+)::(~?\w+)\(", text, re.M):
            if m[1] not in home:
                continue
            below = [layer(f) for f in home[m[1]][0]]
            if below and all(who not in MAY[b].split() for b in below) and not allowed(below[0], f"{m[1]}::{m[2]}"):
                bad.append(f"{name}:{line(text, m.start())}: {below[0]} leaves {m[1]}::{m[2]} to {who}")

    if "--list" in sys.argv[1:]:
        for name in texts:
            print(f"{layer(name):9} {name}")
        print("\nskipped, because the file or its section has something of its own with this name:")
        for s, names in sorted(skipped.items()):
            print(f"{s}: {', '.join(sorted(names))}")
    for b in bad:
        print(b)
    print(f"layers: {len(bad)} problems; see the top of tests/layers.py" if bad else "layers: ok")
    return 1 if bad else 0


sys.exit(main())
