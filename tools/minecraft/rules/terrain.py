"""The land: where the ground is, water, bridges, slopes, and what lies beyond the edge of the model."""
import dataclasses
import heapq
from typing import ClassVar

import numpy as np
from scipy import ndimage as ndi
from scipy import sparse
from scipy.sparse import csgraph

import grids
from city import SOIL, Cover, Kind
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
    hills: float = 60.  # what is grass or earth on top may rise so far above the nearest road, and is no roof; 0: it is like the rest
    path: int = 4  # a way over a hill belongs to it, up to twice as wide as this

    def apply(self, city):
        top = city.height_of(self.top)
        firm = np.isin(city.kind[:, :, :top], (Kind.SOLID, Kind.WATER)).any(2)
        city.inside = ndi.binary_fill_holes(grids.largest_part(firm))
        roof = grids.highest(city.solid, 0)
        standing = self.standing_room(city.solid, city.kind)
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
        usual, hill = rise.copy(), np.zeros(city.size, bool)
        low = roof < street + self.roof
        if self.hills:
            hill = np.isin(np.take_along_axis(cover, roof[..., None], 2)[..., 0], (Cover.GRASS, Cover.DIRT)) & (roof < top) & city.inside
            if hill.any():
                level = np.abs(roof - roof[grids.nearest(hill)]) <= 2  # a path, but not a tower on a lawn
                hill |= ndi.binary_closing(hill, iterations=self.path) & (roof < top) & level
            rise[hill] = np.maximum(rise[hill], self.hills)
            low |= hill
        open_sky = grids.distance_to(low & city.inside) <= self.under_roof
        city.open = open_sky
        standing[:, :, top:] = False
        self.spread(city, standing, np.where(start, road, -1), street, rise, open_sky)

        city.raised = hill & city.reached & (city.land - street >= usual)
        here = np.take_along_axis(cover, city.floor[..., None].astype(int), 2)[..., 0]
        city.cover = np.where(city.reached, here, Cover.NONE).astype(np.uint8)
        return f'reached {int(city.reached.sum())} of {int(city.inside.sum())} cells'

    @staticmethod
    def standing_room(solid, kind):
        """Blocks with two free ones above."""
        free = ~solid & (kind != Kind.WATER)
        standing = np.zeros_like(solid)
        standing[:, :, :-3] = solid[:, :, :-3] & free[:, :, 1:-2] & free[:, :, 2:-1]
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
        city.tunnel, city.guessed = tunnel, tunnel & ~hollow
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

    Ground above such a way becomes a deck. Of several floors below it the lowest is the land, and those in between stay as blocks.
    """
    table: ClassVar[str] = 'underpasses'
    depth: float = 2.5  # they lie at least this far below the street
    step: float = 1.51  # from one cell to the next: also down from a platform to the rails
    headroom: int = 3  # between the two layers, at least
    size: int = 60  # cells; smaller ones stay closed
    rise: float = 1.  # open places, and the ways, lie at most this far above it
    width: int = 2  # the way down is this much wider on both sides than one cell
    lowest: bool = True  # False: only the highest floor stays
    landing: int = 3  # cells of land at the ends of stairs, before a floor of blocks begins

    def apply(self, city):
        city.spans = city.deck.copy()
        standing = Ground.standing_room(city.solid, city.kind) & (city.layers < city.street[..., None] + self.rise) & city.inside[..., None]
        x, z, y = places = np.nonzero(standing)
        surface = y + np.where(city.table.half[city.blocks[places]], .5, 1.)
        links = self.links(places, surface, standing.shape)
        known = city.reached[x, z] & (city.floor[x, z] == y)
        order, before = self.walk(links, known)
        cover = city.table.cover[city.blocks[places]]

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

        surfaces = surface
        chosen = np.flatnonzero(way)  # sorted by height within a column: the highest that fits stays
        first = self.stairs(links, surface, way | known)[chosen] + 2 * (cover[chosen] == Cover.ROAD)
        x, z, y, surface = x[chosen], z[chosen], y[chosen], surface[chosen]
        below, fits = city.reached[x, z], under_ground[chosen]
        city.halls = (x + city.west, z + city.north, y) if self.lowest else (np.zeros(0, int),) * 3
        city.sill = np.full(city.size, np.nan)
        if self.lowest:
            new = ~below  # there the highest is the ground, and what lies deeper is below it
            self.lay(city, x[new], z[new], y[new], surface[new])
            below[:] = True
            fits = city.floor[x, z] - y > self.headroom
            last = np.lexsort((-y, first))  # what comes last stays: a street, or else stairs, or else the lowest
            x, z, y, surface, below, fits = x[last], z[last], y[last], surface[last], below[last], fits[last]
        city.deck[x[fits], z[fits]] = True
        city.under_deck[x[fits], z[fits]] = surface[fits]
        if fits.any():  # the deck goes on over pillars
            floor_below = city.under_deck[grids.nearest(city.deck & ~np.isnan(city.under_deck))]
            city.deck |= ndi.binary_closing(city.deck, iterations=2) & city.reached & (city.floor - floor_below > self.headroom)
        self.lay(city, x[~below], z[~below], y[~below], surface[~below])
        if self.lowest:
            self.find_sills(city, places, links, surfaces, way, known)
        return f'{int(big.sum())} cells in {len(np.unique(part[big]))} places, {int(fits.sum())} of them below ground'

    @staticmethod
    def lay(city, x, z, y, surface):
        """These floors become ground."""
        city.reached[x, z], city.floor[x, z], city.land[x, z] = True, y, surface
        city.cover[x, z] = city.table.cover[city.blocks[x, z, y]]

    @staticmethod
    def find_sills(city, places, links, surface, way, known):
        """Where land goes over into a floor of blocks."""
        x, z, _ = places
        land = np.where(city.deck, city.under_deck, city.land)[x, z] == surface
        blocks = way & ~known & (surface > np.where(city.deck, city.under_deck, city.land)[x, z])
        sill = way & land & city.deck[x, z] & (links @ blocks.astype(np.int32) > 0)
        city.sill[x[sill], z[sill]] = surface[sill]

    def stairs(self, links, surface, way):
        """Floors with a higher one on one side and a lower one on another, and those near them. As land they become a slope one can walk up."""
        pairs = links.tocoo()
        both = way[pairs.row] & way[pairs.col]
        a, climb = pairs.row[both], surface[pairs.col[both]] - surface[pairs.row[both]]
        up, down = np.zeros(len(way), bool), np.zeros(len(way), bool)
        up[a[climb > .3]] = True
        down[a[climb < -.3]] = True
        stair = up & down
        for _ in range(self.landing):
            stair |= (links @ stair.astype(np.int32) > 0) & way
        return stair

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
class Hills(Rule):
    """Ground may lie over other ground: a hill over a tunnel. The lower one is the land, and the hill becomes a deck, which keeps its grass."""
    table: ClassVar[str] = 'hills'
    on: bool = True  # False: a hill over a tunnel stays a heap of blocks, and grass over an underpass is paved
    soil: float = .5  # share of grass and earth in a hill; anything else, such as a footbridge or a terrace, stays blocks
    size: int = 60  # cells; smaller ones stay blocks
    step: float = 1.01  # from one cell to the next
    headroom: int = 3  # between the two layers, at least

    def apply(self, city):
        city.roof = np.zeros(city.size, np.uint8)
        city.lap, city.over, city.hem = (np.zeros(city.size, bool) for _ in range(3))
        if not self.on:
            return 'off'
        standing = Ground.standing_room(city.solid, city.kind) & city.inside[..., None]
        standing &= city.layers >= grids.highest(city.solid, 0)[..., None]  # under the open sky
        standing |= (city.layers == city.floor[..., None]) & city.reached[..., None]
        x, z, y = places = np.nonzero(standing)
        surface = y + np.where(city.table.half[city.blocks[places]], .5, 1.)
        ways = Underpasses(step=self.step)
        links = ways.links(places, surface, standing.shape)
        order, _ = ways.walk(links, city.reached[x, z] & (city.floor[x, z] == y))
        found = np.zeros(len(x), bool)
        found[order] = True
        higher = found & city.reached[x, z] & (y - city.floor[x, z] > self.headroom)
        wrong = higher & city.guessed[x, z]  # Bridges took the road in a tunnel for its roof there
        city.deck[x[wrong], z[wrong]] = False
        third = higher & city.deck[x, z]
        city.over[x[third], z[third]] = True
        over = np.flatnonzero(higher & ~city.deck[x, z])
        soft = np.isin(city.table.cover[city.blocks[x[over], z[over], y[over]]], SOIL)
        if len(over):
            _, part = csgraph.connected_components(links[over][:, over], directed=False)
            size = np.bincount(part)
            hill = (size >= self.size) & (np.bincount(part, soft) >= self.soil * size)
            other = over[~hill[part]]
            city.over[x[other], z[other]] = True
            over = over[hill[part]]
        blocks = np.full(city.size, np.nan)  # what stays one of blocks
        rest = np.setdiff1d(np.flatnonzero(higher), over)
        blocks[x[rest], z[rest]] = surface[rest]
        x, z, y, surface = x[over], z[over], y[over], surface[over]
        city.under_deck[x, z] = city.land[x, z]
        city.deck[x, z] = True
        Underpasses.lay(city, x, z, y, surface)
        self.overlap(city, blocks)
        city.roof = np.where(city.deck & ~np.isnan(city.under_deck) & np.isin(city.cover, SOIL), city.cover, Cover.NONE).astype(np.uint8)
        return f'{len(over)} cells of hill over other ground, {int((city.roof > 0).sum())} of grass and earth over ways'

    def overlap(self, city, blocks):
        """The land rises from the floor of a way to the ground beside it within one cell, which would be a ditch along the deck. So the deck covers it.

        blocks: the height of a lawn or a way out of blocks above other ground, nan elsewhere. Beside those it is the same.
        """
        deck = city.deck & (~city.spans | city.tunnel) & ~np.isnan(city.under_deck)
        heap = ~np.isnan(blocks) & ~city.deck
        height, below = np.where(heap, blocks, city.land), np.where(heap, city.land, city.under_deck)
        around = [np.pad(values, 1, constant_values=out) for values, out in ((deck | heap, False), (height, np.nan), (below, np.nan), (heap, False))]
        for i in range(3):
            for j in range(3):
                beside, height, below, heaped = (values[i:i + city.size[0], j:j + city.size[1]] for values in around)
                with np.errstate(invalid='ignore'):  # nan is not near anything
                    level = beside & (np.abs(height - city.land) <= self.step + .1)
                    city.lap |= level & (city.land - below > self.headroom) & ~(heaped & city.raised)  # a raised lawn ends in a wall there: see Walls
                    city.hem |= level & heaped
        city.lap &= city.reached & ~city.deck & ~heap
        city.hem &= city.deck | city.lap
        city.deck |= city.lap
        city.under_deck[city.lap] = city.land[city.lap]


@dataclasses.dataclass
class Slopes(Rule):
    """Neighbours half a metre or a metre apart become one slope. Bigger steps stay steps."""
    table: ClassVar[str] = 'slopes'
    step: float = 1.05  # the biggest step that is smoothed
    shift: float = 1.1  # how far a cell moves at most
    rounds: int = 160
    footing: int = 11  # cells: how wide an area counts as near the end of a bridge
    below: bool = True  # the ground below a deck as well; False: stairs down there stay as steep as they are
    lap: ClassVar[float] = 1 / 8  # the land lies so far below a deck that reaches over it, as in Tunnel::LAP of the game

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
        even = self.smooth(ground, city.reached)
        whole = (city.roof > 0) | city.lap  # these go on at the height of the ground beside them
        city.deck_height = np.where(whole, even, city.deck_height)
        below = np.where(city.lap, even - self.lap, below)
        city.bottom = np.full(city.size, np.nan)
        if self.below:
            way = deck & ~city.spans & ~city.lap & ~np.isnan(below)
            ground = np.where(way, below, ground)
            smooth = self.smooth(ground, city.reached, np.where(way, below, even), ~way | ~np.isnan(city.sill))
            city.bottom = np.where(way, below, np.nan)
            below = np.where(way, smooth, below)
        land = np.where(open_land, even, np.nan)
        land = np.where(deck & ~np.isnan(below), below, land)
        land = np.where(np.isnan(land) & (city.river | deck), city.river_bed, land)
        city.land = np.where(np.isnan(land) & city.pond, city.water, land)

        cover = np.where(deck & ~(city.lap & np.isin(city.cover, SOIL)), np.where(np.isnan(below), Cover.WET, Cover.WALK), city.cover)
        city.cover = np.where((city.river & ~open_land) | city.pond, Cover.WET, cover)
        return ''

    def smooth(self, height, valid, begin=None, fixed=False):
        """Lets heights flow between neighbours that are joined by a small step. begin: the heights to begin with, if they are others; fixed: these stay."""
        start = np.where(valid, height, 0.)
        joined_x = (np.abs(np.diff(start, axis=0)) <= self.step) & valid[1:] & valid[:-1]
        joined_z = (np.abs(np.diff(start, axis=1)) <= self.step) & valid[:, 1:] & valid[:, :-1]
        height = start.copy() if begin is None else np.where(valid, begin, 0.)
        kept = height
        for _ in range(self.rounds):
            flow = np.zeros_like(height)
            along_x = np.diff(height, axis=0) * joined_x
            flow[:-1] += along_x
            flow[1:] -= along_x
            along_z = np.diff(height, axis=1) * joined_z
            flow[:, :-1] += along_z
            flow[:, 1:] -= along_z
            height = np.clip(height + flow * .24, start - self.shift, start + self.shift)
            if begin is not None:
                height = np.where(fixed, kept, height)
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


@dataclasses.dataclass
class Walls(Rule):
    """A lawn on a terrace ends in a wall. The land would come through that as a steep bank, so it stays low there, and the wall stands on it as blocks.

    After Roads, because a road may cut into a terrace.
    """
    table: ClassVar[str] = 'walls'
    drop: float = 2.  # metres; where less is between the two sides the land just slopes
    gap: int = 4  # cells: a footbridge that ends so near a terrace goes on to it, over a road that cuts into that
    thick: int = 3  # cells: so far into what one cannot walk on the land is that of the lower side

    def apply(self, city):
        high = city.raised & ~city.road
        if not high.any():
            return 'none'
        joined = ndi.binary_closing(np.pad(city.over | high, self.gap), np.ones((3, 3)), self.gap)[(slice(self.gap, -self.gap),) * 2]
        joined &= (city.raised | ~city.reached) & city.road & (grids.distance_to(city.over) <= 2 * self.gap) & city.over.any()
        city.over |= joined
        low = city.road | (city.reached & ~city.raised & (city.cover != Cover.WET))
        beside = ndi.minimum_filter(np.where(low, city.land, np.inf), 3)
        edge = high & ~city.deck & (city.land - beside > self.drop)
        foot = grids.nearest(low)
        top = ndi.maximum_filter(np.where(high, city.land, -np.inf), 2 * self.thick + 1)
        closed = ~city.reached & city.inside & ~low & (top - city.land[foot] > self.drop) & (grids.distance_to(low | edge) <= self.thick)
        behind = ndi.binary_dilation(edge | closed, np.ones((3, 3))) & high & ~edge & ~city.deck  # the deck covers the ditch between wall and lawn

        soil = np.isin(city.cover, SOIL)
        city.roof = np.where(behind & soil, city.cover, city.roof).astype(np.uint8)
        city.deck_cover = np.where(behind, np.where(soil, city.cover, Cover.WALK), city.deck_cover)
        city.deck_height = np.where(behind, city.land, city.deck_height)
        city.cover = np.where(behind & ~soil, Cover.WALK, np.where(edge, city.cover[foot], city.cover))
        city.land = np.where(behind, city.land - Slopes.lap, np.where(edge | closed, city.land[foot], city.land))
        city.reached &= ~(edge | joined & city.raised)
        city.deck |= behind
        city.lap |= behind
        return f'{int(edge.sum() + closed.sum())} cells of wall'
