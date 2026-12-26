#!/usr/bin/env python3
"""Turns a city built in Minecraft into the data a map of the game is built from.

    python3 -I tools/minecraft/world.py   WORLD.mcworld WORKDIR    decode the blocks (once)
    python3 -I tools/minecraft/convert.py CITY.toml WORKDIR OUT

OUT.inc becomes C++ data, which is built into the program. OUT.map, or a folder, becomes a map file, which needs no new build: put it into the folder `maps`
beside the saved games and begin a level on it in the menu, under LEVELS.

CITY.toml says what is true of one world only: see tools/melbourne/city.toml. blocks.toml says what each kind of block is. The rules are in rules/, one class
for each; they are applied in the order of RULES. Needs numpy and scipy.
"""
import os
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)  # python3 -I leaves it out
sys.dont_write_bytecode = True  # no __pycache__ among the sources

import config  # noqa: E402
import mapfile  # noqa: E402
import pack  # noqa: E402
from city import City, Map  # noqa: E402
from rules import RULES  # noqa: E402


def load(path):
    """Reads the file of a city. Returns the settings of the map and the rules, ready to be applied."""
    tables = config.read(path)
    kinds = {'map': Map} | {rule.table: rule for rule in RULES}
    unknown = [name for name in tables if name not in kinds]
    if unknown:
        raise config.ConfigError(f'{path}: unknown table {", ".join(unknown)}; it can have {", ".join(kinds)}')
    tables['blocks'] = config.read(os.path.join(HERE, 'blocks.toml')) | tables.get('blocks', {})
    parsed = {name: config.parse(kind, tables.get(name, {}), f'{path}: {name}') for name, kind in kinds.items()}
    return parsed.pop('map'), list(parsed.values())


def convert(path, folder, out):
    spec, rules = load(path)
    city = City.load(folder, spec)
    for rule in rules:
        start = time.monotonic()
        note = rule.apply(city)
        print(f'{rule.table:13} {time.monotonic() - start:5.1f} s  {note}', flush=True)
    kind = mapfile if out.endswith('.map') or os.path.isdir(out) else pack
    print(f'wrote {out}: {kind.write(city, out)}')
    return city


if __name__ == '__main__':
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    try:
        convert(*sys.argv[1:])
    except config.ConfigError as error:
        sys.exit(str(error))
