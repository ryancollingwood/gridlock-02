"""The land: where the ground is, water, bridges, slopes, and what lies beyond the edge of the model."""
import dataclasses
import heapq
from typing import ClassVar

import numpy as np
from scipy import ndimage as ndi
from scipy import sparse
from scipy.sparse import csgraph

import grids
from city import Cover, Kind
from config import Box, ConfigError, Place

from .base import Rule


@dataclasses.dataclass
class Steep:
    """Where the ground rises further above the nearest road than elsewhere."""
    box: Box
    rise: float


@dataclasses.dataclass
class Ground(Rule):
    """Finds the ground from the roads outwards: in small steps, wherever there is room to stand under the open sky."""
    table: ClassVar[str] = 'ground'
    top: int  # the ground is below this level everywhere
    road_top: int | None = None  # and roads below this one, which keeps out roofs of the same blocks
    step: float = 1.01  # from one cell to the next
    rise: float = 2.6  # above the nearest road
    drop: float = 11.  # below it
    steep: list[Steep] = dataclasses.field(default_factory=list)
    roof: float = 7.  # what reaches less far above the road does not count as cover from the sky
    under_roof: float = 5.  # how far in from the open the ground is followed

    def apply(self, city):
        top = city.height_of(self.top)
        firm = np.isin(city.kind[:, :, :top], (Kind.SOLID, Kind.WATER)).any(2)
        city.inside = ndi.binary_fill_holes(grids.largest_part(firm))
        roof = grids.highest(city.solid, 0)
        standing = self.standing_room(city)
        cover = city.table.cover[city.blocks]

        road_top = city.height_of(self.road_top or self.top)
        road = np.where((cover == Cover.ROAD) & standing & (city.layers < road_top), city.layers, -1).max(2)
        start = (road >= 0) & (roof - road < 1)
        if not start.any():
            raise ConfigError('no road found: does blocks.paving name what the roads are paved with, and is ground.top above them?')
        street = ndi.gaussian_filter(road[grids.nearest(start)].astype(float), 6) + 1

        city.street = street
        rise = np.full(city.size, self.rise)
        for steep in self.steep:
            rise[grids.in_boxes(city.x, city.z, [steep.box])] = steep.rise
        open_sky = grids.distance_to((roof < street + self.roof) & city.inside) <= self.under_roof
        city.open = open_sky
        standing[:, :, top:] = False
        self.spread(city, standing, np.where(start, road, -1), street, rise, open_sky)

        here = np.take_along_axis(cover, city.floor[..., None].astype(int), 2)[..., 0]
        city.cover = np.where(city.reached, here, Cover.NONE).astype(np.uint8)
        return f'reached {int(city.reached.sum())} of {int(city.inside.sum())} cells'

    @staticmethod
    def standing_room(city):
        """Blocks with two free ones above."""
        free = ~city.solid & (city.kind != Kind.WATER)
        standing = np.zeros_like(city.solid)
        standing[:, :, :-3] = city.solid[:, :, :-3] & free[:, :, 1:-2] & free[:, :, 2:-1]
        return standing

    def spread(self, city, standing, start, street, rise, open_sky):
        """Goes from cell to cell, the smallest climb first."""
        size_x, size_z = city.size
        floors = np.argwhere(standing)  # sorted by x, z and y
        first = np.searchsorted(floors[:, 0] * size_z + floors[:, 1], np.arange(size_x * size_z + 1)).tolist()
        surface = np.where(city.table.half[city.blocks[tuple(floors.T)]], .5, 1.) + floors[:, 2]
        layer, surface = floors[:, 2].tolist(), surface.tolist()
        # plain lists are much faster than arrays here
        street, rise, allowed = street.tolist(), rise.tolist(), open_sky.tolist()
        reached = np.zeros(city.size, bool)
        land = np.full(city.size, np.nan)
        floor = np.zeros(city.size, np.int16)

        half = city.table.half
        heap = [(0., int(x), int(z), int(start[x, z]), start[x, z] + (.5 if half[city.blocks[x, z, start[x, z]]] else 1.))
                for x, z in np.argwhere(start >= 0)]
        heapq.heapify(heap)
        while heap:
            climb, x, z, y, height = heapq.heappop(heap)
            if reached[x, z]:
                continue
            reached[x, z], land[x, z], floor[x, z] = True, height, y
            for a, b in ((x + 1, z), (x - 1, z), (x, z + 1), (x, z - 1)):
                if not (0 <= a < size_x and 0 <= b < size_z) or reached[a, b] or not allowed[a][b]:
                    continue
                cell = a * size_z + b
                for i in range(first[cell], first[cell + 1]):
                    step = abs(surface[i] - height)
                    if step <= self.step and -self.drop < surface[i] - street[a][b] < rise[a][b]:
                        heapq.heappush(heap, (climb + .02 + step, a, b, layer[i], surface[i]))
                        break
        city.reached, city.land, city.floor = reached, land, floor


@dataclasses.dataclass
class River:
    top: int  # its water is below this level; water above it is a pond
    bed: int  # level of the bed


@dataclasses.dataclass
class Water(Rule):
    """The river is the low water, and all that hangs together with it. Other water under the open sky is a pond."""
    table: ClassVar[str] = 'water'
    river: River | None = None

    def apply(self, city):
        city.water = grids.highest(city.kind == Kind.WATER, -1)
        river_top = 0
        city.river = np.zeros(city.size, bool)
        if self.river:
            river_top = max(city.height_of(self.river.top), 0)
            city.river_bed = float(city.height_of(self.river.bed))
            low = (city.water >= 0) & (city.water < river_top)
            city.river = low | (grids.largest_part(ndi.binary_closing(low, iterations=3)) & (city.water >= 0))
        roof = grids.highest(city.solid, 0)
        city.pond = (city.water >= river_top) & ~city.reached & (roof <= city.water + 1)
        return f'{int(city.river.sum())} cells of river, {int(city.pond.sum())} of ponds'


@dataclasses.dataclass
class Bridge:
    name: str
    box: Box
    above: int  # its surface is above this level


@dataclasses.dataclass
class Tunnel:
    name: str
    box: Box


@dataclasses.dataclass
class Bridges(Rule):
    """Where the ground has water, a road or a path under it, it becomes a deck: a second layer over the land."""
    table: ClassVar[str] = 'bridges'
    bridges: list[Bridge] = dataclasses.field(default_factory=list)
    tunnels: list[Tunnel] = dataclasses.field(default_factory=list)
    thickness: int = 9  # of the deck, at most
    headroom: int = 3  # below it, at least
    span: int = 31  # a pier is part of the bridge when there is air under the deck within half of this

    def apply(self, city):
        tunnel = grids.in_boxes(city.x, city.z, [tunnel.box for tunnel in self.tunnels])
        bridge = np.zeros(city.size, bool)
        near_bridge = np.zeros(city.size, bool)
        for item in self.bridges:
            box = grids.in_boxes(city.x, city.z, [item.box]) & city.reached
            near_bridge |= box
            bridge |= box & (city.land > city.height_of(item.above))
        hollow, below = self.look_below(city, (tunnel & city.reached) | near_bridge)

        tunnel = ndi.binary_closing(hollow & tunnel, iterations=2) & city.reached
        tunnel = ndi.binary_opening(tunnel, iterations=2)
        near_hollow = ndi.maximum_filter(hollow, (1, self.span)) | ndi.maximum_filter(hollow, (self.span, 1))
        city.deck = (ndi.binary_opening(bridge, iterations=2) & near_hollow) | tunnel
        if tunnel.any():
            below = np.where(tunnel & np.isnan(below), below[grids.nearest(~np.isnan(below))], below)
        city.under_deck = below
        return f'{int((city.deck & ~tunnel).sum())} cells of bridge, {int(tunnel.sum())} over tunnels'

    def look_below(self, city, where):
        """Where there is room below the ground, and the height of what lies under it: nan for water."""
        hollow = np.zeros(city.size, bool)
        below = np.full(city.size, np.nan)
        for x, z in np.argwhere(where):
            solid = city.solid[x, z]
            floor = city.floor[x, z]
            ceiling = floor - 1
            while ceiling > 4 and solid[ceiling]:
                ceiling -= 1
            ground = ceiling
            while ground > 4 and not solid[ground] and city.kind[x, z, ground] != Kind.WATER:
                ground -= 1
            if floor - ceiling < self.thickness and ceiling - ground >= self.headroom:
                hollow[x, z] = True
                if city.kind[x, z, ground] != Kind.WATER:
                    below[x, z] = ground + 1
        return hollow, below


@dataclasses.dataclass
class Underpasses(Rule):
    """Covered ways below the street, and open places one only comes to through a covered way: walks on from the ground to where there is a roof.

    Ground above such a way becomes a deck.
    """
    table: ClassVar[str] = 'underpasses'
    depth: float = 2.5  # they lie at least this far below the street
    step: float = 1.51  # from one cell to the next: also down from a platform to the rails
    headroom: int = 3  # between the two layers, at least
    size: int = 60  # cells; smaller ones stay closed
    rise: float = 1.  # open places, and the ways, lie at most this far above it
    width: int = 2  # the way down is this much wider on both sides than one cell

    def apply(self, city):
        standing = Ground.standing_room(city) & (city.layers < city.street[..., None] + self.rise) & city.inside[..., None]
        x, z, y = places = np.nonzero(standing)
        surface = y + np.where(city.table.half[city.blocks[places]], .5, 1.)
        links = self.links(places, surface, standing.shape)
        known = city.reached[x, z] & (city.floor[x, z] == y)
        order, before = self.walk(links, known)

        found = np.zeros(len(x), bool)
        found[order] = True
        found &= ~known
        under_ground = city.reached[x, z] & (city.floor[x, z] - y > self.headroom)
        above_street = surface - city.street[x, z]
        yard = city.open[x, z] & ~city.reached[x, z] & (above_street < self.rise)
        low = np.flatnonzero(found & (under_ground | yard | (above_street < -self.depth)))
        _, part = csgraph.connected_components(links[low][:, low], directed=False)
        big = np.bincount(part)[part] >= self.size
        way = self.way_down(low[big], part[big], order, before, known)
        for _ in range(self.width):
            way |= (links @ way.astype(np.int32) > 0) & found
        way[low[big]] = True

        chosen = np.flatnonzero(way)  # sorted by height within a column: the highest that fits stays
        x, z, y, surface = x[chosen], z[chosen], y[chosen], surface[chosen]
        below, fits = city.reached[x, z], under_ground[chosen]
        city.deck[x[fits], z[fits]] = True
        city.under_deck[x[fits], z[fits]] = surface[fits]
        if fits.any():  # the deck goes on over pillars
            floor_below = city.under_deck[grids.nearest(city.deck & ~np.isnan(city.under_deck))]
            city.deck |= ndi.binary_closing(city.deck, iterations=2) & city.reached & (city.floor - floor_below > self.headroom)
        x, z, y, surface = x[~below], z[~below], y[~below], surface[~below]
        city.reached[x, z], city.floor[x, z], city.land[x, z] = True, y, surface
        city.cover[x, z] = city.table.cover[city.blocks[x, z, y]]
        return f'{int(big.sum())} cells in {len(np.unique(part[big]))} places, {int(fits.sum())} of them below ground'

    def links(self, places, surface, shape):
        """Which floors one can step between, as a matrix."""
        number = np.full(shape, -1, np.int32)
        number[places] = np.arange(len(surface))
        ends = []
        for axis in (0, 1):
            along = np.moveaxis(number, axis, 0)
            for climb in range(-2, 3):
                a = along[:-1, :, max(0, -climb):shape[2] - max(0, climb)]
                b = along[1:, :, max(0, climb):shape[2] - max(0, -climb)]
                both = (a >= 0) & (b >= 0)
                a, b = a[both], b[both]
                near = np.abs(surface[a] - surface[b]) <= self.step
                ends.append((a[near], b[near]))
        a, b = (np.concatenate(side) for side in zip(*ends))
        links = sparse.coo_matrix((np.ones(len(a), np.int32), (a, b)), (len(surface), len(surface))).tocsr()
        return links + links.T

    @staticmethod
    def walk(links, known):
        """Goes out from the known floors. Returns the floors in the order in which they are found, and for each the one before it."""
        count = len(known)
        start = np.flatnonzero(known)
        door = sparse.coo_matrix((np.ones(len(start), np.int32), (np.zeros(len(start), int), start)), (1, count))
        joined = sparse.bmat([[links, None], [door, sparse.csr_matrix((1, 1), dtype=np.int32)]]).tocsr()
        order, before = csgraph.breadth_first_order(joined, count, directed=True)
        return order[1:], before

    @staticmethod
    def way_down(low, part, order, before, known):
        """The shortest way from known ground to each part."""
        rank = np.empty(len(before), np.int64)
        rank[order] = np.arange(len(order))
        way = np.zeros(len(known), bool)
        nearest_first = np.argsort(rank[low])
        for i in np.unique(part[nearest_first], return_index=True)[1]:
            floor = low[nearest_first[i]]
            while not known[floor]:
                way[floor] = True
                floor = before[floor]
        return way


@dataclasses.dataclass
class Slopes(Rule):
    """Neighbours half a metre or a metre apart become one slope. Bigger steps stay steps."""
    table: ClassVar[str] = 'slopes'
    step: float = 1.05  # the biggest step that is smoothed
    shift: float = 1.1  # how far a cell moves at most
    rounds: int = 160
    footing: int = 11  # cells: how wide an area counts as near the end of a bridge

    def apply(self, city):
        ground, deck = city.land, city.deck
        city.deck_height = self.smooth(np.where(deck, ground, 0), city.reached)
        open_land = city.reached & ~deck
        below = city.under_deck
        solid = deck & np.isnan(below) & (city.water < 0)  # the ends of a bridge stand on the lowest ground near by
        if (deck & ~solid).any():
            lowest = ndi.minimum_filter(np.where(np.isnan(below), np.inf, below), self.footing)
            lowest = np.where(np.isfinite(lowest), lowest, np.nan)
            below = np.where(solid, lowest[grids.nearest(deck & ~solid)], below)
            below = np.where(solid & ~np.isnan(lowest), lowest, below)
        land = np.where(open_land, self.smooth(ground, city.reached), np.nan)
        land = np.where(deck & ~np.isnan(below), below, land)
        land = np.where(np.isnan(land) & (city.river | deck), city.river_bed, land)
        city.land = np.where(np.isnan(land) & city.pond, city.water, land)

        cover = np.where(deck, np.where(np.isnan(below), Cover.WET, Cover.WALK), city.cover)
        city.cover = np.where((city.river & ~open_land) | city.pond, Cover.WET, cover)
        return ''

    def smooth(self, height, valid):
        """Lets heights flow between neighbours that are joined by a small step."""
        start = np.where(valid, height, 0.)
        joined_x = (np.abs(np.diff(start, axis=0)) <= self.step) & valid[1:] & valid[:-1]
        joined_z = (np.abs(np.diff(start, axis=1)) <= self.step) & valid[:, 1:] & valid[:, :-1]
        height = start.copy()
        for _ in range(self.rounds):
            flow = np.zeros_like(height)
            along_x = np.diff(height, axis=0) * joined_x
            flow[:-1] += along_x
            flow[1:] -= along_x
            along_z = np.diff(height, axis=1) * joined_z
            flow[:, :-1] += along_z
            flow[:, 1:] -= along_z
            height = np.clip(height + flow * .24, start - self.shift, start + self.shift)
        return height


@dataclasses.dataclass
class Surroundings(Rule):
    """Widens the map, and lays ground under the buildings and beyond the edge of the model."""
    table: ClassVar[str] = 'surroundings'
    margin: int = 104  # metres of made-up surroundings
    floor: float | None = None  # they are at least at this level
    river: list[list[Place]] = dataclasses.field(default_factory=list)  # outlines of the river beyond the edge of the model

    def apply(self, city):
        city.widen(self.margin)
        river = np.zeros(city.size, bool)
        for corners in self.river:
            river |= grids.in_polygon(city.x + .5, city.z + .5, corners) & ~city.inside
        city.outside = ~city.inside & ~river
        city.river = river | (city.river & city.inside)
        city.cover = np.where(river, Cover.WET, city.cover)
        land = np.where(river, city.river_bed, city.land)

        known = ~np.isnan(land)
        dry = known & (city.cover != Cover.WET)
        filled = land[grids.nearest(dry)]
        for blur in (12, 6, 3, 1.5):  # from the known land inwards, ever finer
            mixed = np.where(dry, land, filled)
            filled = np.where(known, mixed, ndi.gaussian_filter(mixed, blur))
        city.land = np.where(known, land, filled)
        if self.floor is not None:
            city.land = np.where(city.outside, np.maximum(city.land, city.height_of(self.floor)), city.land)
        return f'{city.size[0]} by {city.size[1]} cells'
