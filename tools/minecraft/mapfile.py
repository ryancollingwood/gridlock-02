"""Writes a city as a map file, which the game reads without being built again: MapFile in src/city/05c_map_file.inc says what is in it."""
import hashlib
import os
import re
import zlib

import numpy as np

import config
import pack
from city import Cover
from grids import distance_to, grow, nearest
from rules.roads import Traffic

SIZE = 64, 2048  # the least and the most cells along one side
BYTES = 8 << 20  # the most of a file


def write(city, out):
    """Writes the city to the file `out`, or into the folder `out` under the name by which the game looks for it."""
    known = config.read(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'blocks.toml'))['materials']
    if [material.name for material in city.table.materials] != [material['name'] for material in known]:
        raise config.ConfigError('blocks.materials: the game knows only those of blocks.toml, in their order, so a map file cannot have others')
    number = identity(city)
    path = os.path.join(out, f'{number}.map') if os.path.isdir(out) else out
    raw, data = pack.packed(city)
    body = '\n'.join([*places(city, number), *roads(city), *houses(city), grid(city), f'cells {len(raw)} {len(data)}', '']).encode('ascii') + data
    if len(body) + 40 > BYTES:
        raise config.ConfigError(f'the map takes {len(body)} bytes; a map file can have {BYTES}')
    with open(path, 'wb') as file:
        file.write(f'gridlock-map 1 {zlib.crc32(body):08x}\n'.encode('ascii') + body)
    return f'{len(body)} bytes; the game looks for it as maps/{number}.map'


def identity(city):
    """The number by which levels know the map. It is the same each time the city is converted, so its levels find the new version."""
    spec = city.spec
    return hashlib.sha256(f'{spec.source}|{spec.prefix}|{title(city)}'.encode()).hexdigest()[:16]


def title(city):
    return plain(city.spec.places.name or city.spec.prefix, 32)


def plain(name, most):
    """Only what the game takes for a name."""
    name = re.sub(r'[%\\"|`]|[^ -z]', '', name).strip()[:most].strip()
    return name or 'NO NAME'


def numbers(*values):
    return ' '.join(f'{value:.9g}' for value in values)


# ---- the places that every map needs ----
def places(city, number):
    wanted = city.spec.places
    yield f'id {number}'
    yield f'name {title(city)}'
    if wanted.slogan:
        yield f'slogan {plain(wanted.slogan, 60)}'
    yield f'drive {wanted.drive.name.lower()}'
    yield 'look melbourne'
    x0, z0 = city.spec.origin
    west, north = city.west - x0, city.north - z0
    yield f'chart {numbers(west, west + city.size[0], north, north + city.size[1])}'
    spots = Spots(city)
    home = spots.take([wanted.home] if wanted.home else [])[0]
    yield f'home {home}'
    for spot in spots.take([wanted.flat] if wanted.flat else [], away=15):
        yield f'flat {spot} HOME'
    for verb, name, given in (('hospital', 'HOSPITAL', wanted.hospital), ('police', 'POLICE', wanted.police), ('paint', 'PAINT SHOP', wanted.paint)):
        for spot in spots.take(given):
            yield f'{verb} {spot} {name}'


class Spots:
    """Finds places on the footway, away from each other, for whatever the settings do not say. Everybody looks at the nearest road."""

    def __init__(self, city):
        self.city = city
        self.sea = city.height_of(city.spec.sea)
        self.to_road = nearest(city.paved)
        away = distance_to(city.paved)
        standing = city.solid.any(2) | city.thin.any(2)
        built = grow(grow(standing[:, :, None]))[:, :, 0]
        self.free = np.isin(city.cover, (Cover.WALK, Cover.PLAZA, Cover.GRASS)) & ~built & ~city.deck & ~city.outside & (away > 2.5) & (away < 9)
        self.taken = []

    def take(self, given, away=150):
        """The places in `given`, in blocks, or if there are none one that is made up, about so many metres from home."""
        cells = [self.city.nearest_cell(x, z) for x, z in given] or [self.made_up(away)]
        self.taken += cells
        return [self.written(*cell) for cell in cells]

    def made_up(self, away):
        i, j = np.nonzero(self.free)
        if not len(i):
            raise config.ConfigError('map.places: no free footway was found; say where home, hospital, police, paint and flat are')
        if not self.taken:
            x0, z0 = self.city.cell(*self.city.spec.origin)  # the first one, home, near the middle of the city
            best = np.argmin(np.hypot(i - x0, j - z0))
        else:  # and not beside another one
            apart = np.min([np.hypot(i - a, j - b) for a, b in self.taken], 0)
            home = np.hypot(i - self.taken[0][0], j - self.taken[0][1])
            best = np.argmax(np.minimum(apart, away) - 2 * np.maximum(home - away, 0))
        return int(i[best]), int(j[best])

    def written(self, i, j):
        city = self.city
        x0, z0 = city.spec.origin
        a, b = (int(index[i, j]) for index in self.to_road)
        yaw = np.arctan2(b - j, a - i)
        ground = city.deck_height[i, j] if city.deck[i, j] else city.land[i, j]
        return numbers(city.west + i + .5 - x0, ground - self.sea, city.north + j + .5 - z0, yaw)


# ---- roads and houses ----
def roads(city):
    x0, z0 = city.spec.origin
    sea = city.height_of(city.spec.sea)
    index = {name: i for i, name in enumerate(city.nodes)}
    yield f'next {max(len(index), len(city.pieces), len(city.buildings))}'
    ends = {name: [piece.road for piece in city.pieces if name in (piece.start, piece.end)] for name in index}
    for name, (x, z) in city.nodes.items():
        yield f'node {index[name]} {numbers(x - x0, city.node_heights[name] - sea, z - z0)} {lights(ends[name]):d}'
    for number, piece in enumerate(city.pieces):
        road = piece.road
        kind = Traffic.TWO_WAY if road.traffic == Traffic.BOULEVARD else road.traffic  # the game goes by its width
        kept = pack.needed_points(piece.line, piece.height)
        points = ' '.join(numbers(piece.line[i][0] - x0, piece.height[i] - sea, piece.line[i][1] - z0) for i in kept)
        yield (f'road {number} {index[piece.start]} {index[piece.end]} {kind:d} {road.tram:d} {numbers(road.half_width)} {len(kept)} {points} '
               f'{plain(road.name, 32)}')


def lights(meeting):
    """Signals where three streets meet and one of them is wide, or four of any kind but lanes: as Shaping::lights in the game."""
    streets = [road for road in meeting if road.traffic != Traffic.ONE_WAY]
    return len(streets) >= 4 or (len(streets) >= 3 and any(road.half_width > 7 for road in streets))


def houses(city):
    x0, z0 = city.spec.origin
    sea = city.height_of(city.spec.sea)
    for number, b in enumerate(city.buildings):
        corners = ' '.join(f'{numbers(round(x - x0, 1), round(z - z0, 1))} {facing:d}' for x, z, facing in b.outline)
        yield f'house {number} {numbers(b.footway - sea, b.height)} {b.glass} {b.tint} {b.wall} {b.number} {len(b.outline)} {corners}'


def grid(city):
    if not all(SIZE[0] <= side <= SIZE[1] for side in city.size):
        raise config.ConfigError(f'the map is {city.size[0]} x {city.size[1]} cells; a side can have {SIZE[0]} to {SIZE[1]}')
    x0, z0 = city.spec.origin
    return f'grid {int(city.west - x0)} {int(city.north - z0)} {numbers(-city.height_of(city.spec.sea))}'
