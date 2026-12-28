#!/usr/bin/env python3
"""Converts a small made-up world with tools/minecraft and looks what became of it. Needs numpy and scipy; it does not need the game.

    python3 tests/minecraft.py            what is lost, and whether tunnels, hills, stations and bridges came out as they should
    python3 tests/minecraft.py OUT.map    writes the map as well, to look at it in the game

The world has six places side by side, from north to south, each beside a street in the west that joins them:
a street and a footpath through a hill; a street over a street; a passage under a street; a station with a hall and a platform below it; and a footbridge over
a street over a passage. South of the first one there is a terrace as well.
"""
import contextlib
import io
import json
import os
import sys
import tempfile

try:
    import numpy as np
    import scipy  # noqa: F401
except ImportError:
    sys.exit('minecraft: skipped, numpy and scipy are missing')

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools', 'minecraft'))
import convert  # noqa: E402
import mapfile  # noqa: E402
from city import City, Cover  # noqa: E402

NAMES = ['air', 'stone', 'grass', 'concretePowder|color=gray', 'stonebrick', 'quartz_block', 'log', 'leaves']
AIR, STONE, GRASS, STREET, BRICK, QUARTZ, LOG, LEAVES = range(len(NAMES))
WIDE, DEEP, GROUND = 260, 420, 30  # the block of the ground: one stands at 31
HILL, PATH, CROSS, PASSAGE, STATION, BRIDGE = (30 + 62 * i for i in range(6))  # z of the middle of each place
TERRACE = 185, 215, 48, 76  # west, east, north, south

SETTINGS = '''
[map]
source = "a made-up world"
prefix = "Try"
area = [0, 0, 260, 420]
levels = [0, 80]
origin = [130, 210]
sea = 27.0
[blocks]
paving = [{ block = "concretePowder", cover = "road" }]
[ground]
top = 60
road_top = 45
%s
[backdrop]
seed = 1
lines = []
[roads]
roads = [
  { name = "WEST", through = ["N", "A0", "C0", "D0", "E0", "F0", "S"], half_width = 4 },
  { name = "A", through = ["A0", "A1"], half_width = 4 },
  { name = "C", through = ["C0", "C1"], half_width = 4 },
  { name = "CROSS", through = ["X0", "X1"], half_width = 15, low = true },
  { name = "D", through = ["D0", "D1"], half_width = 4 },
  { name = "E", through = ["E0", "E1"], half_width = 4 },
  { name = "F", through = ["F0", "F1"], half_width = 4 },
]
[roads.nodes]
N = [14, 4]
S = [14, 410]
A0 = [14, 30.5]
A1 = [235, 30.5]
C0 = [14, 154.5]
C1 = [235, 154.5]
X0 = [124, 126]
X1 = [124, 183]
D0 = [14, 216.5]
D1 = [235, 216.5]
E0 = [14, 278.5]
E1 = [235, 278.5]
F0 = [14, 340.5]
F1 = [235, 340.5]
'''
OFF = 'hills = 0\n[underpasses]\nlowest = false\n[hills]\non = false\n[slopes]\nbelow = false\n'


def world():
    v = np.zeros((WIDE, DEEP, 256), np.uint16)
    v[:, :, :GROUND] = STONE
    v[:, :, GROUND] = GRASS

    def street(z):
        v[18:240, z - 4:z + 5, GROUND] = STREET

    def hill(z, top=14, west=90, east=170, wide=22):
        for h in range(1, top + 1):  # each step is a block high and a block deep
            part = slice(west + h, east - h), slice(z - wide + h, z + wide + 1 - h)
            v[part][:, :, GROUND + h - 1] = STONE
            v[part][:, :, GROUND + h] = GRASS

    def dig(west, east, north, south, floor, room, block):
        v[west:east, north:south, floor + 1:floor + 1 + room] = AIR
        v[west:east, north:south, floor] = block

    def stairs(west, z, count, south):  # down from the ground
        for i in range(count):
            at = z + south * i
            v[west:west + 4, at, GROUND - count + 1 + i:GROUND + 1] = AIR
            v[west:west + 4, at, GROUND - count + i] = BRICK

    v[10:18, :, GROUND] = STREET
    street(HILL)
    hill(HILL)
    dig(80, 180, HILL - 4, HILL + 5, GROUND, 5, STREET)
    v[18:240, PATH - 1:PATH + 2, GROUND] = BRICK
    hill(PATH)
    dig(80, 180, PATH - 2, PATH + 3, GROUND, 4, BRICK)
    v[130, PATH, GROUND + 15:GROUND + 20] = LOG  # a tree on the hill, right over the tunnel
    v[127:134, PATH - 3:PATH + 4, GROUND + 20:GROUND + 23] = LEAVES

    west, east, north, south = TERRACE  # a lawn 6 m up, with a wall around it, and a parapet in the north and west; steps lead up in the east
    v[west:east, north:south, GROUND + 1:GROUND + 6] = STONE
    v[west:east, north:south, GROUND + 6] = GRASS
    v[west:east, north, GROUND + 1:GROUND + 9] = v[west, north:south, GROUND + 1:GROUND + 9] = BRICK
    for i in range(5):
        v[east + i, north + 4:south - 4, GROUND + 1:GROUND + 6 - i] = GRASS

    street(CROSS)
    for x in range(60, 190):  # ramps, and between them a bridge
        h = min(7, (x - 60) // 4, (189 - x) // 4)
        if h > 0:
            v[x, CROSS - 4:CROSS + 5, GROUND + 1:GROUND + h] = STONE
            v[x, CROSS - 4:CROSS + 5, GROUND + h] = STREET
    v[112:136, CROSS - 4:CROSS + 5, GROUND + 1:GROUND + 6] = AIR
    v[120:128, CROSS - 31:CROSS + 31, GROUND] = STREET

    street(PASSAGE)
    dig(90, 150, PASSAGE - 15, PASSAGE + 16, GROUND - 8, 5, QUARTZ)
    stairs(110, PASSAGE + 16, 8, 1)
    stairs(110, PASSAGE - 16, 8, -1)

    street(STATION)
    dig(90, 150, STATION - 15, STATION + 16, GROUND - 14, 5, QUARTZ)
    dig(90, 150, STATION - 15, STATION + 16, GROUND - 7, 5, QUARTZ)
    stairs(110, STATION + 16, 7, 1)
    for i in range(8):  # from the hall to the platform
        v[125 + i, STATION + 4:STATION + 8, GROUND - 6 - i:GROUND - 1] = AIR
        v[125 + i, STATION + 4:STATION + 8, GROUND - 7 - i] = BRICK

    street(BRIDGE)
    dig(90, 130, BRIDGE - 12, BRIDGE + 13, GROUND - 8, 5, QUARTZ)
    stairs(100, BRIDGE + 13, 8, 1)
    v[112:116, BRIDGE - 9:BRIDGE + 10, GROUND + 7] = BRICK
    for i in range(7):
        for z in (BRIDGE - 10 - i, BRIDGE + 10 + i):
            v[112:116, z, GROUND + 1:GROUND + 8 - i] = BRICK
    return v


def converted(folder, extra=''):
    path = os.path.join(folder, 'city.toml')
    with open(path, 'w', encoding='utf-8') as file:
        file.write(SETTINGS % extra)
    spec, rules = convert.load(path)
    city, notes = City.load(folder, spec), {}
    with contextlib.redirect_stdout(io.StringIO()):
        for rule in rules:
            notes[rule.table] = rule.apply(city)
    return city, notes


class Look:
    """What there is at a place, in blocks of the world."""
    def __init__(self, city, x, z):
        i, j = x - city.west, z - city.north
        self.land, self.cover = city.land[i, j], city.cover[i, j]
        self.deck = city.deck_height[i, j] if city.deck[i, j] else None
        self.deck_cover = city.deck_cover[i, j]
        self.blocks = city.solid[i, j]


def main():
    wrong = []

    def check(good, what):
        if not good:
            wrong.append(what)
            print('WRONG:', what)

    with tempfile.TemporaryDirectory() as folder:
        np.save(os.path.join(folder, 'mm.npy'), world())
        with open(os.path.join(folder, 'mm.json'), 'w', encoding='utf-8') as file:
            json.dump({'names': NAMES, 'x0': 0, 'z0': 0}, file)
        city, notes = converted(folder)
        old, before = converted(folder, OFF)

    def near(height, wanted, by=.5):
        return height is not None and abs(height - wanted) < by

    for z, cover, name in ((HILL, Cover.ROAD, 'street'), (PATH, Cover.WALK, 'footpath')):
        at = Look(city, 130, z + 1)
        check(near(at.land, GROUND + 1) and at.cover == cover, f'the {name} runs through the hill')
        check(near(at.deck, GROUND + 15, .9) and at.deck_cover == Cover.GRASS, f'the hill over the {name} is grass')
        side = [Look(city, 130, z + away) for away in range(3, 6)]
        check(all(near(max(at.land, at.deck or 0), GROUND + 15, .95) for at in side), f'there is no ditch beside the {name}')
        check(not any(at.blocks[k] for at in side for k in range(GROUND + 15, GROUND + 18)), f'nothing comes through the grass over the {name}')
    check(any(abs(x + city.west - 130) < 2 and abs(z + city.north - PATH) < 2 and 6 < height < 9 for x, z, height, _ in city.trees),
          'the tree on the hill has its height from the hill')
    west, east, north, south = TERRACE
    for z, inwards, name in ((north, 1, 'with a parapet'), (south - 1, -1, 'without one')):
        lawn = [Look(city, 200, z + inwards * i) for i in range(1, 6)]
        check(all(near(max(at.land, at.deck or 0), GROUND + 7, .6) for at in lawn), f'the terrace is a lawn right up to its wall {name}')
        wall = Look(city, 200, z)
        check(wall.land < GROUND + 1.6 and wall.blocks[GROUND + 2:GROUND + 7].all(), f'the wall {name} is of blocks, and no land comes through it')
    at = Look(city, 124, CROSS)
    top = np.where(city.deck, city.deck_height, city.land)
    for a, b in ((np.s_[1:], np.s_[:-1]), (np.s_[:, 1:], np.s_[:, :-1])):
        seam = (city.lap[a] & ~city.deck[b] | city.lap[b] & ~city.deck[a]) & (city.reached & ~city.road)[a] & (city.reached & ~city.road)[b]
        step = np.abs(top[a] - top[b])[seam]
        check(len(step) > 100 and step[step < .6].max() < .3, 'the ground goes on evenly from the land to the roof of a tunnel')  # what is higher is a wall
    check((city.cover == city.roof)[city.lap & (city.roof > 0)].all(), 'under the edge of a lawn the land is a lawn too')
    check(near(at.land, GROUND + 1) and near(at.deck, GROUND + 8), 'a street crosses over another one')
    beside = [Look(city, x, CROSS - 4) for x in range(136, 143)]  # the lower street is wider than its tunnel there
    check(all(near(max(at.land, at.deck or 0), GROUND + 8, .7) for at in beside), 'the lower one digs no trench into it')
    at = Look(city, 100, PASSAGE)
    check(near(at.land, GROUND - 7) and near(at.deck, GROUND + 1), 'the passage is under the street')
    at = Look(city, 100, STATION)
    check(near(at.land, GROUND - 13) and near(at.deck, GROUND + 1), 'the platform is the land and the street the deck')
    check(at.blocks[GROUND - 7] and not at.blocks[GROUND - 6:GROUND - 1].any(), 'the hall between them has a floor and is empty')
    way = [Look(city, x, STATION + 5) for x in range(123, 137)]
    climbs = [a.land - b.land for a, b in zip(way, way[1:])]
    check(near(way[0].land, GROUND - 6) and max(climbs) < .96,
          'the stairs to the platform are a slope one can walk up: the game lets nobody up one of 1 m to 1 m')
    check(all(Look(city, 113, z).blocks[GROUND + 7] for z in range(BRIDGE - 9, BRIDGE + 10)), 'the footbridge is whole')
    check(Look(city, 113, BRIDGE - 14).land < GROUND + 3, 'its stairs are no hill')

    check(notes['lost'].startswith('99.9%'), 'nearly all can be walked on: ' + notes['lost'])
    check(before['lost'].count('lost:') > notes['lost'].count('lost:'), 'without the rules more is lost')
    check('below the street' in before['lost'] and 'under a hill' in before['lost'], 'and the list says where: ' + before['lost'])
    check(not old.roof.any() and not old.lap.any() and np.isnan(old.sill).all(), 'without the rules there are no roofs')
    if len(sys.argv) > 1:
        print(mapfile.write(city, sys.argv[1]))
    print('minecraft:', f'{len(wrong)} wrong' if wrong else 'ok')
    return bool(wrong)


if __name__ == '__main__':
    sys.exit(main())
