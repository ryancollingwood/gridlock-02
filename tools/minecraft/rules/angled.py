"""Buildings at any angle. Each gets the convex outline round its roof."""
import dataclasses

import numpy as np
from scipy import ndimage as ndi
from scipy.spatial import ConvexHull

import grids
from city import Building, Cover

from .facade import Facing, Window, count_materials, looks


@dataclasses.dataclass
class AngledRule:
    """Looks from the top down, so that a tower is found first and then the podium round it."""
    lowest: float = 6.  # a building is higher than this
    filled: float = .35  # share of a column that is solid
    storey: int = 5  # metres from one look to the next
    smallest: int = 90  # cells
    cover: float = .74  # share of the outline that the roof fills, or it is tried again lower down
    corners: int = 8  # of an outline, at most
    cut: float = .25  # share of the outline that may be cut off where it reaches over a road

    def take(self, city, box, landmarks, first):
        """Takes the buildings out of the city. Returns them, numbered from `first`."""
        window = Window(city, box, landmarks)
        tall = window.roof - window.ground
        built = (tall > self.lowest) & ~window.road & ~window.deck & (window.solid.sum(2) > self.filled * tall)
        roof = window.even_roof(built)
        built &= roof > 0
        if not built.any():
            return []
        found, gone = self.find(window, built, roof)

        x, z = np.arange(window.size[0])[:, None] + .5, np.arange(window.size[1])[None, :] + .5
        plans = [grids.in_hull(x, z, hull) for hull, _ in found]
        occupied = np.any(plans, axis=0) if plans else np.zeros(window.size, bool)
        buildings = [self.building(window, hull, top, plan, occupied, first + i)
                     for i, ((hull, top), plan) in enumerate(zip(found, plans))]

        ours = gone | occupied
        others = (tall > 5) & ~ours
        clearing = (ours | (ndi.binary_dilation(ours, iterations=5) & ~others)) & ~window.landmark & ~window.deck
        window.solid &= ~(clearing & ~window.road)[..., None]
        window.thin &= ~clearing[..., None]
        window.cover[clearing & (window.cover == Cover.NONE)] = Cover.STONE
        window.cover[occupied] = Cover.NONE
        return buildings

    # ---- outlines ----
    def find(self, window, built, roof):
        """Returns (outline, height of the roof) for each building, and the cells that go."""
        found = []
        gone, seen = np.zeros(window.size, bool), np.zeros(window.size, bool)
        for low in range(int(roof.max()) - self.storey + 1, int(roof[built].min()) - self.storey, -self.storey):
            labels, _ = ndi.label(built & (roof >= low) & ~seen)
            for i, box in enumerate(ndi.find_objects(labels), 1):
                patch = labels[box] == i
                if patch.sum() < self.smallest:
                    continue
                if window.landmark[box][patch].mean() > .3:
                    seen[box] |= patch
                    continue
                hull = hull_of(np.argwhere(patch) + [box[0].start, box[1].start])
                if ndi.binary_fill_holes(np.pad(patch, 1)).sum() / grids.area(hull) < self.cover:
                    continue
                seen[box] |= patch
                hull = self.off_the_road(grids.clockwise(self.drop_corners(hull)), window.road)
                if hull:
                    found.append((hull, float(np.median(window.roof[box][patch]))))
                    gone[box] |= patch
        return found, gone

    def drop_corners(self, hull):
        """Leaves out corners that make little difference, and as many more as it takes."""
        hull, small = list(hull), max(5, .012 * grids.area(hull))
        while len(hull) > 3:
            loss = corner_areas(hull)
            i = int(np.argmin(loss))
            if len(hull) <= self.corners and loss[i] > small:
                break
            del hull[i]
        return hull

    def off_the_road(self, hull, road):
        """Cuts off what reaches over a carriageway. None if too little would be left."""
        whole = grids.area(hull)
        for _ in range(4):
            overlap = largest_overlap(hull, road)
            if overlap is None:
                break
            hull = best_cut(hull, overlap)
            if hull is None or grids.area(hull) < (1 - self.cut) * whole:
                return None
            hull = [tuple(map(float, corner)) for i, corner in enumerate(hull) if np.hypot(*np.subtract(corner, hull[i - 1])) > .8]
        while len(hull) > self.corners:
            del hull[int(np.argmin(corner_areas(hull)))]
        return hull if len(hull) > 2 else None

    # ---- looks ----
    @staticmethod
    def building(window, hull, top, plan, occupied, number):
        wall = plan & ~ndi.binary_erosion(plan, iterations=3)
        ground = np.median(window.ground[plan])
        glass, tint, colour = looks(window.city.table, count_materials(window.solid[wall], window.material[wall], ground, top))
        outline, front = [], []
        for start, end in grids.edges(hull):
            facing, seen = look_out(window, start, end, plan, occupied)
            front += seen
            outline.append((start[0] + window.west, start[1] + window.north, facing))
        footway = float(np.median(front)) if front else float(ground)
        return Building(footway, max(4.6, top - footway), glass, tint, colour, number, outline)


def hull_of(cells):
    corners = np.concatenate([cells + corner for corner in ([0, 0], [1, 0], [0, 1], [1, 1])]).astype(float)
    return [tuple(corner) for corner in corners[ConvexHull(corners).vertices]]


def corner_areas(hull):
    """What the outline would lose without each of its corners."""
    return [grids.area([hull[i - 1], hull[i], hull[(i + 1) % len(hull)]]) for i in range(len(hull))]


def largest_overlap(hull, road):
    """The middles of the cells of the largest piece of road under the outline, or None."""
    low = [max(0, int(min(corner[k] for corner in hull))) for k in (0, 1)]
    high = [min(road.shape[k], int(max(corner[k] for corner in hull)) + 1) for k in (0, 1)]
    x, z = np.meshgrid(np.arange(low[0], high[0]) + .5, np.arange(low[1], high[1]) + .5, indexing='ij')
    under = road[low[0]:high[0], low[1]:high[1]] & grids.in_hull(x, z, hull)
    labels, count = ndi.label(under, np.ones((3, 3)))
    if not count:
        return None
    piece = labels == 1 + int(np.argmax(np.bincount(labels.ravel())[1:]))
    return np.stack([x[piece], z[piece]], 1)


def best_cut(hull, overlap):
    """Cuts the outline along a straight line so that the overlap is off and as much as possible is left."""
    middle, best = np.mean(hull, axis=0), None
    for angle in np.arange(0, np.pi, np.pi / 36):
        away = np.array((np.cos(angle), np.sin(angle)))
        if away @ (overlap.mean(0) - middle) < 0:
            away = -away
        limit = (overlap @ away).min() - .9
        rest = []
        for a, b in grids.edges(hull):
            over_a, over_b = np.dot(a, away) - limit, np.dot(b, away) - limit
            if over_a <= 0:
                rest.append(a)
            if over_a * over_b < 0:
                rest.append((a[0] + (b[0] - a[0]) * over_a / (over_a - over_b), a[1] + (b[1] - a[1]) * over_a / (over_a - over_b)))
        if len(rest) > 2 and (best is None or grids.area(rest) > grids.area(best)):
            best = rest
    return best


def look_out(window, start, end, plan, occupied):
    """What most of a wall looks at, and the heights of the ground in front of it where that is a street."""
    size_x, size_z = window.size
    (ax, az), (bx, bz) = start, end
    length = np.hypot(bx - ax, bz - az)
    along_x, along_z = (bx - ax) / length, (bz - az) / length
    out_x, out_z = -along_z, along_x
    votes, front = np.zeros(4, int), []
    for t in np.arange(.5, length, 1.):
        facing = Facing.REAR
        for distance in np.arange(1, 17, .7):
            x, z = int(ax + along_x * t + out_x * distance), int(az + along_z * t + out_z * distance)
            if not (0 <= x < size_x and 0 <= z < size_z):
                break
            if window.road[x, z]:
                facing = Facing.STREET
                front.append(window.ground_at(int(ax + along_x * t + out_x * 2), int(az + along_z * t + out_z * 2)))
                break
            if occupied[x, z] and not plan[x, z]:
                facing = Facing.PARTY if distance < 3 else Facing.REAR
                break
        votes[facing] += 1
    return Facing(int(np.argmax(votes))), front
