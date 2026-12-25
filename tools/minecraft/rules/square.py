"""Buildings that are made of rectangles, as in the grid of a city centre."""
import dataclasses

import numpy as np
from scipy import ndimage as ndi

from city import Building, Cover

from .facade import Facing, Window, count_materials, looks

SIDES = {'north': (0, -1), 'east': (1, 0), 'south': (0, 1), 'west': (-1, 0)}


@dataclasses.dataclass
class Part:
    """A rectangle of a building, in cells of the window."""
    west: int
    north: int
    east: int
    south: int
    patch: int  # the patch of roof it was cut from: parts of one patch are one building
    top: float

    @property
    def cells(self):
        return slice(self.west, self.east), slice(self.north, self.south)

    def walls(self):
        """South, east, north and west wall: where each begins, which way it runs, which way it looks and how long it is."""
        width, depth = self.east - self.west, self.south - self.north
        return [((self.west, self.south), (1, 0), (0, 1), width), ((self.east, self.south), (0, -1), (1, 0), depth),
                ((self.east, self.north), (-1, 0), (0, -1), width), ((self.west, self.north), (0, 1), (-1, 0), depth)]


@dataclasses.dataclass
class SquareRule:
    """Squares patches of roof up into a few rectangles. Tells the walls apart by what lies in front of them."""
    lowest: float = 5.  # a building is higher than this
    filled: float = .5  # share of a column that is solid
    storey: int = 3  # roofs within so many metres are one patch
    smallest: int = 45  # cells; smaller patches go
    parts: int = 7  # rectangles in a building, at most
    cover: float = .62  # share of the patch that the rectangles cover, or it stays as it was built
    wide: float = 7.  # a road whose half width is above this is an avenue

    def take(self, city, box, avenues, landmarks, first):
        """Takes the buildings out of the city. Returns them, numbered from `first`."""
        window = Window(city, box, landmarks)
        tall = window.roof - window.ground
        built = (tall > self.lowest) & (window.solid.sum(2) > self.filled * tall) & ~window.road & ~window.landmark
        roof = window.even_roof(built)
        built &= roof > 0
        if not built.any():
            return []
        patches = self.merge_small(self.patches(built, roof), roof)
        parts, owner, gone = self.square_up(window, patches, built)
        self.share_gaps(window, parts, owner, gone)

        street = StreetView(window, parts, owner, tall, self.avenues(city, window), avenues)
        materials = self.count(window, parts)
        buildings = [self.building(window, street, i, part, materials[part.patch], first) for i, part in enumerate(parts, 1)]

        own = owner > 0
        yard = gone & ~own
        awnings = ndi.binary_dilation(own, iterations=6) & ~window.landmark & (patches == 0)  # they go with their buildings, like signs
        clearing = own | gone | awnings
        window.clear(clearing)
        window.cover[own] = Cover.NONE
        window.cover[(yard | (clearing & (window.cover == Cover.NONE))) & ~own] = Cover.STONE
        return buildings

    # ---- patches of roof ----
    def patches(self, built, roof):
        """Numbers the cells: those that touch and are about equally high get the same number."""
        labels, count = np.zeros(built.shape, int), 0
        for low in range(int(roof[built].min()), int(roof.max()) + 1, self.storey):
            new, found = ndi.label(built & (roof >= low) & (roof < low + self.storey) & (labels == 0))
            labels = np.where(new > 0, new + count, labels)
            count += found
        return labels

    @staticmethod
    def merge_small(labels, roof):
        """Joins small patches to the neighbour they share most of their edge with, if it is about as high."""
        count = labels.max()
        for least in (12, 30, 70):
            size = np.bincount(labels.ravel(), minlength=count + 1)
            height = np.concatenate([[0.], ndi.median(roof, labels, range(1, count + 1))])
            shared = shared_edges(labels)
            target = np.arange(count + 1)
            for i in np.argsort(size):
                if i and 0 < size[i] < least and i in shared:
                    target[i] = max(shared[i], key=lambda j: shared[i][j] / (1 + .1 * abs(height[i] - height[j])))
            for _ in range(6):  # follow chains to their end
                target = target[target]
            labels = target[labels]
        return labels

    # ---- rectangles ----
    def square_up(self, window, patches, built):
        """Returns the rectangles, the number of the one that owns each cell counted from 1, and the cells that go."""
        parts = []
        owner = np.zeros(window.size, int)
        gone = np.zeros(window.size, bool)
        for number, box in enumerate(ndi.find_objects(patches), 1):
            if box is None:
                continue
            around = tuple(slice(max(0, side.start - 3), side.stop + 3) for side in box)
            patch = patches[around] == number
            area = patch.sum()
            if area < self.smallest:
                gone[around] |= patch
                continue
            closed = ndi.binary_closing(np.pad(patch, 4), np.ones((5, 5)))[4:-4, 4:-4]
            usable = closed & (patch | ~built[around]) & ~window.road[around] & (owner[around] == 0) & ~window.landmark[around]
            found = self.rectangles(usable, max(28, .05 * area))
            if sum(patch[a:c, b:d].sum() for a, b, c, d in found) / area < self.cover:
                continue
            gone[around] |= patch
            left, top = around[0].start, around[1].start
            for a, b, c, d in found:
                part = Part(a + left, b + top, c + left, d + top, number, 0.)
                part.top = float(np.median(window.roof[part.cells]))
                parts.append(part)
                owner[part.cells] = len(parts)
        return parts, owner, gone

    def rectangles(self, mask, smallest):
        """The largest rectangles in a mask, one after the other."""
        found, left = [], mask.copy()
        while len(found) < self.parts:
            size, rectangle = largest_rectangle(left)
            if size < smallest:
                break
            a, b, c, d = rectangle
            found.append(rectangle)
            left[a:c, b:d] = False
        return found

    @staticmethod
    def share_gaps(window, parts, owner, gone):
        """Lets the rectangles grow into what the squaring up has left open between them."""
        size_x, size_z = window.size
        for _ in range(6):
            for number, part in enumerate(parts, 1):
                rows, columns = part.cells
                for side, step in (('west', -1), ('east', 1), ('north', -1), ('south', 1)):
                    edge = getattr(part, side)
                    line = slice(edge - 1, edge) if step < 0 else slice(edge, edge + 1)
                    across = side in ('west', 'east')
                    if line.start < 0 or line.stop > (size_x if across else size_z):
                        continue
                    strip = (line, columns) if across else (rows, line)
                    blocked = (owner[strip] != 0).any() or window.road[strip].any() or window.landmark[strip].any()
                    if not blocked and gone[strip].mean() > .5:
                        owner[strip] = number
                        setattr(part, side, edge + step)

    # ---- looks ----
    def avenues(self, city, window):
        """The cells on and beside wide roads."""
        wide = np.zeros(window.size, bool)
        for piece in city.pieces:
            if piece.road.half_width > self.wide:
                reach = int(piece.road.half_width) + 1
                for x, z in piece.line:
                    i, j = int(x - window.west), int(z - window.north)
                    wide[max(0, i - reach):max(0, i + reach), max(0, j - reach):max(0, j + reach)] = True
        return wide

    @staticmethod
    def count(window, parts):
        """The materials of the walls of each building, all its parts together."""
        materials = {}
        for part in parts:
            solid = window.solid[part.cells]
            wall = np.ones(solid.shape[:2], bool)
            wall[2:-2, 2:-2] = False
            ground = np.median(window.ground[part.cells])
            counts = count_materials(solid[wall], window.material[part.cells][wall], ground, part.top)
            materials[part.patch] = materials.get(part.patch, 0) + counts
        return materials

    @staticmethod
    def building(window, street, number, part, materials, first):
        outline, front = [], []
        for (x, z), (along_x, along_z), look, length in part.walls():
            cells = [(x + along_x * t + min(along_x, 0) - max(look[0], 0), z + along_z * t + min(along_z, 0) - max(look[1], 0))
                     for t in range(length)]
            facing = [street.facing(number, *cell, *look) for cell in cells]
            front += [window.ground_at(cx + 2 * look[0], cz + 2 * look[1])
                      for (cx, cz), face in zip(cells, facing) if face in (Facing.STREET, Facing.AVENUE)]
            for start, face in simplify(facing):
                outline.append((x + along_x * start + window.west, z + along_z * start + window.north, face))
        footway = float(np.median(front if front else window.ground[part.cells]))
        height = part.top - footway
        glass, tint, wall = looks(window.city.table, materials)
        return Building(footway, height if height >= 4 else 4.6, glass, tint, wall, first + part.patch, outline)


class StreetView:
    """Tells what lies in front of a wall."""
    def __init__(self, window, parts, owner, tall, wide, avenues):
        self.window, self.parts, self.owner, self.wide = window, parts, owner, wide
        self.landmark = window.landmark & (tall > 5)
        self.avenues = [SIDES[side] for side in avenues]

    def facing(self, number, x, z, look_x, look_z):
        """What part `number` looks at from the cell x, z."""
        size_x, size_z = self.window.size
        part = self.parts[number - 1]
        for distance in range(1, 14):
            a, b = x + look_x * distance, z + look_z * distance
            if not (0 <= a < size_x and 0 <= b < size_z):
                return Facing.AVENUE if (look_x, look_z) in self.avenues else Facing.STREET
            if distance == 1 and self.owner[a, b]:
                return self.neighbour(part, self.parts[self.owner[a, b] - 1])
            if self.window.road[a, b]:
                return Facing.AVENUE if self.wide[a, b] else Facing.STREET
            if self.owner[a, b] or self.landmark[a, b]:
                return Facing.REAR if distance > 1 else Facing.PARTY
        return Facing.REAR

    @staticmethod
    def neighbour(part, other):
        same = other.patch == part.patch and abs(other.top - part.top) < 3
        return Facing.INNER if same or other.top >= part.top - .5 else Facing.PARTY


def shared_edges(labels):
    """How many cells each patch has beside each other patch."""
    shared = {}
    for a, b in ((labels[1:], labels[:-1]), (labels[:, 1:], labels[:, :-1])):
        border = (a != b) & (a > 0) & (b > 0)
        for p, q in zip(a[border].tolist(), b[border].tolist()):
            for one, other in ((p, q), (q, p)):
                beside = shared.setdefault(one, {})
                beside[other] = beside.get(other, 0) + 1
    return shared


def largest_rectangle(mask, narrowest=5):
    """The size and the corners of the largest rectangle in a mask: the largest one under a histogram, row by row."""
    best, corners = 0, None
    height = np.zeros(mask.shape[1], int)  # of the filled cells up to this row
    for row in range(mask.shape[0]):
        height = np.where(mask[row], height + 1, 0)
        rising = []  # (first column, height)
        for column, h in enumerate([*height.tolist(), 0]):
            start = column
            while rising and rising[-1][1] >= h:
                start, high = rising.pop()
                width = column - start
                if min(high, width) >= narrowest and high * width > best:
                    best, corners = high * width, (row - high + 1, start, row + 1, column)
            rising.append((start, h))
    return best, corners


def simplify(facing, narrowest=3):
    """Cuts a wall into stretches that look at the same thing, without tiny ones. Returns (start, facing) for each."""
    stretches = []  # [end, facing]
    for end, face in enumerate(facing, 1):
        if stretches and stretches[-1][1] == face:
            stretches[-1][0] = end
        else:
            stretches.append([end, face])
    i = 0
    while len(stretches) > 1 and i < len(stretches):
        start = stretches[i - 1][0] if i else 0
        if stretches[i][0] - start >= narrowest:
            i += 1
            continue
        next_is_long = i + 1 < len(stretches) and stretches[i + 1][0] - stretches[i][0] >= narrowest
        if i + 1 < len(stretches) and (i == 0 or next_is_long):
            del stretches[i]  # the next one takes it over
        else:
            stretches[i - 1][0] = stretches[i][0]
            del stretches[i]
        i = 0
    result, start = [], 0
    for end, face in stretches:
        if not result or result[-1][1] != face:
            result.append((start, face))
        start = end
    return result
