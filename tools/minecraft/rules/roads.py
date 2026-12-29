"""The roads a car can use."""
import dataclasses
import enum
from typing import ClassVar

import numpy as np
from scipy import ndimage as ndi
from scipy.spatial import cKDTree

import grids
from city import Cover
from config import Place

from .base import Rule
from .terrain import Slopes

STEP = 4.  # metres between the points of a road


class Traffic(enum.IntEnum):
    """The numbers are those the game knows."""
    TRAM_STREET = 0  # two-way, with trams
    TWO_WAY = 1
    ONE_WAY = 2  # in the direction of `through`
    BOULEVARD = 3  # wide


@dataclasses.dataclass
class Road:
    name: str
    through: list[str | Place]  # nodes, and between them places it passes; it is cut into pieces at its nodes
    half_width: float  # of the carriageway
    traffic: Traffic = Traffic.TWO_WAY
    tram: bool = False  # tracks down the middle, kept clear of cars
    snap: bool = False  # look for the true middle of the carriageway beside the line
    low: bool = False  # passes under a deck

    def __post_init__(self):
        ends = [self.through[0], self.through[-1]] if len(self.through) > 1 else [None]
        if not all(isinstance(end, str) for end in ends):
            raise ValueError(f'{self.name}: through has to begin and to end with a node')


@dataclasses.dataclass
class RoadPiece:
    """A road from one node to the next."""
    road: Road
    start: str
    end: str
    line: np.ndarray  # places along its middle, in blocks
    height: np.ndarray | None = None


@dataclasses.dataclass
class Roads(Rule):
    """Lays the roads: evens out their heights, brings the land up or down to them, and marks what has to stay clear."""
    table: ClassVar[str] = 'roads'
    nodes: dict[str, Place]  # junctions and ends
    roads: list[Road]
    search: float = 13.  # how far from the line `snap` looks
    track: float = 3.3  # half the width that the tracks take up
    verge: float = 14.  # how far from a road the footway follows its height
    kerb: float = .14
    dig: float = 2.5  # metres; a low road leaves ground alone that is so far above it
    even: float = .6  # metres; ground with smaller steps than this goes on from the land to the roof of a tunnel
    reach: float = 8.  # cells: so far from the edge of such a roof the ground is evened out

    def __post_init__(self):
        for road in self.roads:
            unknown = [node for node in road.through if isinstance(node, str) and node not in self.nodes]
            if unknown:
                raise ValueError(f'{road.name}: there is no node {", ".join(unknown)}')
        passed = {stop for road in self.roads for stop in road.through if isinstance(stop, str)}
        if set(self.nodes) - passed:
            raise ValueError('nodes without a road: ' + ', '.join(sorted(set(self.nodes) - passed)))

    def apply(self, city):
        city.nodes = self.nodes
        city.pieces = [piece for road in self.roads for piece in self.cut(road)]
        city.node_heights = self.level(city)
        self.grade(city)
        return f'{len(city.pieces)} pieces between {len(self.nodes)} nodes'

    def cut(self, road):
        """The pieces of a road from node to node."""
        start, line = road.through[0], []
        for stop in road.through:
            line.append(self.nodes[stop] if isinstance(stop, str) else stop)
            if isinstance(stop, str) and len(line) > 1:
                yield RoadPiece(road, start, stop, points_along(line, STEP))
                start, line = stop, line[-1:]

    # ---- the course and the height of each piece ----
    def level(self, city):
        """Reads the heights of the pieces off the land, and makes them meet at the nodes. Returns the heights of the nodes."""
        surface = np.where(city.deck, city.deck_height, city.land)
        meeting = {node: [] for node in self.nodes}
        for piece in city.pieces:
            across = normals(piece.line)
            if piece.road.snap:
                piece.line = piece.line + across * self.offsets(city, piece.line, across, piece.road.low and city.lap.any())[:, None]
            piece.height = self.read_heights(city, surface, piece, across)
            meeting[piece.start].append(piece.height[0])
            meeting[piece.end].append(piece.height[-1])
        nodes = {node: float(np.mean(heights)) for node, heights in meeting.items() if heights}
        for piece in city.pieces:
            way = np.arange(len(piece.height)) * STEP
            piece.height += ((nodes[piece.start] - piece.height[0]) * np.exp(-(way / 30) ** 2)
                             + (nodes[piece.end] - piece.height[-1]) * np.exp(-(way[::-1] / 30) ** 2))
        return nodes

    def offsets(self, city, line, across, low):
        """How far the middle of the asphalt is from each point of the line. low: that of the way in a tunnel, not of the street above it."""
        paved = city.paved | city.deck if low else city.paved
        tries = np.arange(-self.search, self.search + .1, .5)[1:-1]
        offsets = []
        for place, normal in zip(line, across):
            cells = [city.nearest_cell(*(place + normal * t)) for t in tries]
            most = min(city.land[cell] for cell in cells) + self.dig if low else np.inf
            hits = [t for t, cell in zip(tries, cells) if paved[cell] and city.land[cell] < most]
            offsets.append(np.mean(hits) if 6 < len(hits) < 50 else 0)
        offsets = ndi.gaussian_filter1d(ndi.median_filter(np.array(offsets), 9), 3)
        from_end = np.minimum(np.arange(len(line)), np.arange(len(line))[::-1])
        return offsets * np.clip(from_end / 5., 0, 1)

    def read_heights(self, city, surface, piece, across):
        half = piece.road.half_width

        def read(values):
            return np.array([np.median([values[city.nearest_cell(*(place + normal * t))]
                                        for t in (-half * .7, -half * .45, half * .45, half * .7)])
                             for place, normal in zip(piece.line, across)])

        heights = read(city.land if piece.road.low else surface)
        if not piece.road.low and any(city.roof[city.nearest_cell(*place)] for place in piece.line):
            heights = self.follow(read(city.land), heights)
        return ndi.gaussian_filter1d(ndi.median_filter(heights, 9, mode='nearest'), 3.5, mode='nearest')

    @staticmethod
    def follow(below, above):
        """Where a road meets a tunnel it goes on at the height at which it comes: through the hill or over it."""
        heights = above.copy()
        single = np.flatnonzero(np.abs(above - below) < 1)
        if not len(single):
            return heights
        for way in (range(single[0], len(above)), range(single[0], -1, -1)):
            last = heights[single[0]]
            for i in way:
                heights[i] = last = min(below[i], above[i], key=lambda height: abs(height - last))
        return heights

    # ---- the land under and beside them ----
    def grade(self, city):
        land, deck = Blend(city.size), Blend(city.size)
        city.road, city.tramway = np.zeros(city.size, bool), np.zeros(city.size, bool)
        for piece in city.pieces:
            line = points_along([tuple(place) for place in piece.line], .5)
            heights = np.interp(np.linspace(0, len(piece.height) - 1, len(line)), np.arange(len(piece.height)), piece.height)
            reach = piece.road.half_width + .5
            near = self.around(city, line, reach)
            cells = np.stack(np.meshgrid(city.x[near[0], 0], city.z[0, near[1]], indexing='ij'), 2).astype(float)
            distance, index = cKDTree(line).query(cells, distance_upper_bound=reach)
            on_road = distance < reach
            if piece.road.low and city.lap.any():  # it is wider than its tunnel in places, and would dig a trench beside the roof
                on_road[on_road] = city.land[near][on_road] - heights[index[on_road]] < self.dig
            height, weight = np.zeros(on_road.shape), np.zeros(on_road.shape)
            height[on_road] = heights[index[on_road]]
            weight[on_road] = 1 / (distance[on_road] + .3) ** 2
            on_deck = on_road & city.deck[near] & (not piece.road.low)
            on_deck &= (city.roof[near] == 0) | (np.abs(city.deck_height[near] - height) <= np.abs(city.land[near] - height))
            land.add(near, on_road & ~on_deck, height, weight)
            deck.add(near, on_deck, height, weight)
            city.road[near] |= on_road
            if piece.road.tram:
                city.tramway[near] |= on_road & (distance < self.track)

        dry = (city.cover != Cover.WET) & (city.cover != Cover.NONE)
        before = np.where(city.deck, city.deck_height, city.land)
        city.land = self.bend(city.land, land, dry | city.outside, city.raised, city.deck & city.lap.any())
        city.deck_height = self.bend(city.deck_height, deck, city.deck)
        self.pave(city, land.used, deck.used)
        self.sew(city, before, np.where(city.deck, deck.used, land.used))
        city.land = np.where(city.lap, np.minimum(city.land, city.deck_height - Slopes.lap), city.land)
        city.land = np.where(np.isnan(city.sill), city.land, np.minimum(city.land, city.sill - Slopes.lap))

    @staticmethod
    def around(city, line, reach):
        """The part of the map that a line comes near to."""
        low = city.nearest_cell(*(line.min(0) - reach - 1))
        high = city.nearest_cell(*(line.max(0) + reach + 1))
        return slice(low[0], high[0] + 1), slice(low[1], high[1] + 1)

    def bend(self, height, road, beside, terrace=False, roofed=False):
        """Puts the roads at their height, and moves the footways beside them along, but not a terrace high above them, nor what is above a roofed road."""
        target = road.mean()
        change = np.where(road.used, target - height, 0)
        distance, index = ndi.distance_transform_edt(~road.used, return_indices=True)
        terrace = terrace | (roofed & road.used)[tuple(index)]
        beside = beside & ~(terrace & (height - target[tuple(index)] > 2))
        change = np.clip(change[tuple(index)], -1.5, 1.5) * np.clip(1 - (distance - 1) / self.verge, 0, 1)
        return np.where(road.used, target, height + np.where(beside, change, 0))

    def sew(self, city, before, road):
        """A lawn goes on from the land to the roof of a tunnel. The roads have moved the two by different amounts, which would leave slits between them."""
        whole = city.lap | (city.roof > 0)
        if not whole.any():
            return
        now = np.where(city.deck, city.deck_height, city.land)
        ground = city.reached & ~road
        rows, columns = ((slice(1, None), slice(None)), (slice(None, -1), slice(None))), ((slice(None), slice(1, None)), (slice(None), slice(None, -1)))
        joined = [ground[a] & ground[b] & (np.abs(before[a] - before[b]) < self.even) for a, b in (rows, columns)]
        seam = np.zeros(city.size, bool)
        for (a, b), together in zip((rows, columns), joined):
            border = together & (city.deck[a] != city.deck[b]) & (whole[a] | whole[b])
            seam[a] |= border
            seam[b] |= border
        if not seam.any():
            return
        free = ground & (grids.distance_to(seam) <= self.reach)
        moved = np.nan_to_num(now - before)
        for _ in range(100):
            flow = np.zeros(city.size)
            for (a, b), together in zip((rows, columns), joined):
                along = (moved[a] - moved[b]) * together
                flow[b] += along
                flow[a] -= along
            moved = np.where(free, moved + flow * .24, moved)
        city.deck_height = np.where(free & city.deck, before + moved, city.deck_height)
        city.land = np.where(free & ~city.deck, before + moved, city.land)

    def pave(self, city, on_land, on_deck):
        cover = np.where(on_land & (city.cover != Cover.TRACK), Cover.ROAD, city.cover)
        cover = np.where(city.tramway & (cover == Cover.ROAD) & ~city.deck, Cover.TRACK, cover)
        city.cover = np.where(city.outside & (cover == Cover.NONE), Cover.WALK, cover)
        roadway = np.where(city.tramway, Cover.TRACK, Cover.ROAD)
        city.deck_cover = np.where(city.deck, np.where(on_deck, roadway, np.where(city.roof > 0, city.roof, Cover.WALK)), Cover.NONE)
        raised = ~city.paved & ~city.raised & (city.cover != Cover.WET) & (grids.distance_to(city.road) < self.verge)
        city.land = np.where(raised, city.land + self.kerb, city.land)
        lifted = city.deck & ~on_deck & ((city.roof == 0) & ~city.lap | (grids.distance_to(city.road) < self.verge))
        city.deck_height = np.where(lifted, city.deck_height + self.kerb, city.deck_height)


class Blend:
    """The mean of the heights of several roads, weighted by how near each is."""
    def __init__(self, size):
        self.total, self.weight = np.zeros(size), np.zeros(size)

    def add(self, part, where, height, weight):
        """part: the slices of the map that the other maps are about."""
        self.total[part] += np.where(where, weight * height, 0)
        self.weight[part] += np.where(where, weight, 0)

    @property
    def used(self):
        return self.weight > 0

    def mean(self):
        return np.where(self.used, self.total / np.maximum(self.weight, 1e-9), 0)


def points_along(places, step):
    """Points along a line, evenly spaced between each two of its places."""
    points = []
    for a, b in zip(places, places[1:]):
        a, b = np.array(a, float), np.array(b, float)
        count = max(1, int(np.hypot(*(b - a)) / step))
        points += [a + (b - a) * i / count for i in range(count)]
    return np.array(points + [np.array(places[-1], float)])


def normals(line):
    """The direction across the line at each of its points."""
    way = np.gradient(line, axis=0)
    way /= np.hypot(way[:, 0], way[:, 1])[:, None]
    return np.stack([-way[:, 1], way[:, 0]], 1)
