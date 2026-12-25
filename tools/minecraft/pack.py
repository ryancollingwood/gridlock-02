"""Writes a city as C++ data. The game unpacks it in city/00c_melbourne.inc and CellMap::unpack (city/00b_cell_map.inc), so they have to change together."""
import re
import zlib

import numpy as np

LINE = 160  # characters of packed data in a line


def packed(city):
    """The cells, and the same packed."""
    raw = b''.join(len(part).to_bytes(4, 'little') + part for part in packed_parts(city))
    deflate = zlib.compressobj(9, zlib.DEFLATED, -15)
    return raw, deflate.compress(raw) + deflate.flush()


def write(city, path):
    raw, data = packed(city)
    lines = [*header(city, len(raw), len(data)), *roads(city), *buildings(city)]
    lines = [with_prefix(line, city.spec.prefix) for line in lines]
    prefix = city.spec.prefix.upper()
    text = base85(data)
    lines += [f'static const char *const {prefix}_DATA[] = {{']
    lines += [f'    R"~({text[i:i + LINE]})~",' for i in range(0, len(text), LINE)]
    lines += ['};', '']
    with open(path, 'w', encoding='utf-8') as file:
        file.write('\n'.join(lines))
    return f'{len(raw)} bytes, packed {len(data)}'


def with_prefix(line, prefix):
    """The templates below are written with the names of Melbourne."""
    line = re.sub(r'\bMel(?=[A-Z])', prefix, line)
    line = re.sub(r'\bMEL_', prefix.upper() + '_', line)
    line = re.sub(r'\bMM_', prefix[0].upper() + 'M_', line)
    return re.sub(r'\bmelRoads', prefix.lower() + 'Roads', line)


# ---- the packed data ----
def packed_parts(city):
    size_x, size_z = city.size
    deck = np.argwhere(city.deck)
    low, high = (deck.min(0), deck.max(0) + 1) if len(deck) else (np.zeros(2, int), np.zeros(2, int))
    on_deck = slice(low[0], high[0]), slice(low[1], high[1])
    sea = city.height_of(city.spec.sea)
    trees = sorted(city.trees, key=lambda tree: (int(tree[1]) // 32, tree[0]))
    yield np.array([size_x, size_z, 2 * len(city.layers), *low, *(high - low), len(trees), len(city.backdrop)], '<i4').tobytes()
    yield heights(city.land - sea, np.ones(city.size, bool))
    yield by_rows(city.cover | (city.outside << 4) | (city.deck << 5))
    yield heights(city.deck_height[on_deck] - sea, city.deck[on_deck])
    yield by_rows(city.deck_cover[on_deck])
    yield from columns(city, city.solid, city.material, city.half, sunk=True)
    yield from columns(city, city.thin & city.open_air, city.table.material[city.blocks], np.zeros_like(city.half), sunk=False)
    yield shorts([((x + .5) * 10, (z + .5) * 10, height * 10, radius * 10) for x, z, height, radius in trees])
    x0, z0 = city.spec.origin
    yield shorts([((b.x - x0) * 10, (b.z - z0) * 10, b.half_width * 10, b.half_depth * 10, b.angle * 1000, (b.ground - sea) * 32,
                   b.height * 10, b.look, b.row) for b in city.backdrop])


def by_rows(values):
    """One byte for each cell, x running fastest."""
    return values.astype(np.uint8).T.tobytes()


def shorts(rows):
    return np.round(np.array(rows)).astype('<i2').T.tobytes()


def varints(values):
    """Seven bits to the byte, the lowest first; the top bit says that more follow."""
    values = np.asarray(values, np.uint64)
    rest = values[:, None] >> (np.arange(5, dtype=np.uint64) * np.uint64(7))
    used = rest > 0
    used[:, 0] = True
    more = np.zeros_like(used)
    more[:, :-1] = used[:, 1:]
    return ((rest & np.uint64(127)).astype(np.uint8) | (more * np.uint8(128)))[used].tobytes()


def heights(height, valid):
    """In steps of 1/32 m, as the difference from what the three cells before would make one expect."""
    steps = np.where(valid, np.round(height * 32).astype(np.int32), 0)
    change = steps.copy()
    change[1:, 1:] -= steps[:-1, 1:] + steps[1:, :-1] - steps[:-1, :-1]
    change[:1, 1:] -= steps[:1, :-1]
    change[1:, :1] -= steps[:-1, :1]
    return varints(((change << 1) ^ (change >> 31)).astype(np.uint32).T.ravel())


def columns(city, filled, material, half, sunk):
    """Every column as runs of one material, in half metres: how many, the gap before each, its length, its material.

    sunk: what stands on the ground reaches into it.
    """
    counts, gaps, lengths, materials = [], [], [], []
    used = filled.any(2)
    for z in range(city.size[1]):
        for x in range(city.size[0]):
            if not used[x, z]:
                counts.append(0)
                continue
            runs = runs_of(filled[x, z], material[x, z], half[x, z])
            if sunk:
                ground = city.land[x, z] * 2
                if runs[0][0] < ground + 2.5:
                    runs[0][0] = max(0, min(runs[0][0], int(ground) - 3))
            counts.append(len(runs))
            end = 0
            for start, stop, number in runs:
                gaps.append(start - end)
                lengths.append(stop - start)
                materials.append(number)
                end = stop
    return varints(counts), varints(gaps), varints(lengths), bytes(materials)


def runs_of(filled, material, half):
    """[start, end, material] for each run. Material 0, which nobody sees, goes with any other."""
    runs = []
    for y in np.flatnonzero(filled).tolist():
        number = int(material[y])
        start, end = 2 * y, 2 * y + (1 if half[y] else 2)
        if runs and runs[-1][1] == start and (runs[-1][2] == number or not number or not runs[-1][2]):
            runs[-1][1] = end
            runs[-1][2] = runs[-1][2] or number
        else:
            runs.append([start, end, number])
    return runs


def base85(data):
    """Digits from 35 up, without the backslash."""
    words = np.frombuffer(data + b'\0' * (-len(data) % 4), '>u4').astype(np.uint64)
    digits = np.stack([words // np.uint64(85 ** power) % np.uint64(85) for power in (4, 3, 2, 1, 0)], 1) + np.uint64(35)
    return np.where(digits >= 92, digits + np.uint64(1), digits).astype(np.uint8).tobytes().decode()


# ---- the tables ----
def header(city, raw, packed):
    x0, z0 = city.spec.origin
    return [
        f'// Made by tools/minecraft/convert.py from {city.spec.source}. Do not edit: change the settings or the converter.',
        '// Origin of the grid, in metres, and the packed data: raw deflate, in base 85 (digits from 35 up, without the backslash).',
        f'static const int MEL_X0 = {city.west - x0}, MEL_Z0 = {city.north - z0}, MEL_RAW = {raw}, MEL_ZIP = {packed};',
        f'static const float MEL_Y0 = {-city.height_of(city.spec.sea):.2f}f;',
        'enum MelMat {',
        *(f'  MM_{material.name.upper()},' for material in city.table.materials),
        '  MM_COUNT',
        '};',
    ]


def roads(city):
    nodes = city.nodes
    x0, z0 = city.spec.origin
    sea = city.height_of(city.spec.sea)
    index = {name: i for i, name in enumerate(nodes)}
    lines = [
        'struct MelNode {', '  float x, y, z;', '};',
        'struct MelRoad {', '  const char *name;', '  int a, b, kind, tram;', '  float hw;', '  std::vector<vec3> p;', '};',
        'static const MelNode MEL_NODE[] = {',
        *(f'    {{{x - x0:.1f}f, {city.node_heights[name] - sea:.2f}f, {z - z0:.1f}f}},  // {name}' for name, (x, z) in nodes.items()),
        '};',
        'static const std::vector<MelRoad> &melRoads() {',
        '  static const std::vector<MelRoad> r = {',
    ]
    for piece in city.pieces:
        road = piece.road
        points = ', '.join(f'{{{x - x0:.1f}f, {y - sea:.2f}f, {z - z0:.1f}f}}'
                           for (x, z), y in ((piece.line[i], piece.height[i]) for i in needed_points(piece.line, piece.height)))
        lines.append(f'      {{"{road.name}", {index[piece.start]}, {index[piece.end]}, {road.traffic:d}, {road.tram:d}, {road.half_width:.1f}f, {{{points}}}}},')
    return lines + ['  };', '  return r;', '}']


def needed_points(line, height):
    """Leaves out points that a straight line would pass through."""
    kept = [0]
    for i in range(1, len(line) - 1):
        a, b = kept[-1], i + 1
        t = (np.arange(a, b + 1) - a) / (b - a)
        rise = np.abs(height[a:b + 1] - (height[a] + (height[b] - height[a]) * t)).max()
        bend = np.hypot(*(line[a:b + 1] - (line[a] + (line[b] - line[a]) * t[:, None])).T).max()
        if rise > .05 or bend > .12:
            kept.append(i)
    return kept + [len(line) - 1]


def buildings(city):
    x0, z0 = city.spec.origin
    sea = city.height_of(city.spec.sea)
    lines = [
        '// The ordinary buildings: the game puts up its own kind in their place. b: parts of one building share it. y: the footway, h: height above it.',
        '// glass: percent, tint: M_CURTAIN style. Its outline is corner .. corner + n of MEL_CORNER; face: what the wall from there to the next looks at.',
        'struct MelHouse {', '  float y, h;', '  uint8_t glass, tint;', '  unsigned wall;', '  int b, corner, n;', '};',
        'struct MelCorner {', '  float x, z;', '  uint8_t face;', '};',
        'static const MelHouse MEL_HOUSE[] = {',
    ]
    corners = []
    for b in city.buildings:
        lines.append(f'    {{{b.footway - sea:.2f}f, {b.height:.1f}f, {b.glass}, {b.tint}, 0x{b.wall:06x}, {b.number}, {len(corners)}, {len(b.outline)}}},')
        corners += [f'{{{round(x - x0, 1):g}, {round(z - z0, 1):g}, {facing:d}}}' for x, z, facing in b.outline]
    lines += ['};', 'static const MelCorner MEL_CORNER[] = {']
    lines += ['    ' + ', '.join(corners[i:i + 10]) + ',' for i in range(0, len(corners), 10)]
    return lines + ['};']
