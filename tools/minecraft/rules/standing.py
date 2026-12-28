"""What stands on the ground: cleared off the roads, filled in where nobody can look, and rid of scraps."""
import dataclasses
from typing import ClassVar

import numpy as np
from scipy import ndimage as ndi

import grids
from city import Cover, Kind

from .base import Rule


@dataclasses.dataclass
class Standing(Rule):
    """Takes the ground out of what is solid, and whatever stands in the way on a road."""
    table: ClassVar[str] = 'standing'
    clearance: float = 6.  # above a road
    clearance_below: float = 4.6  # above a road under a deck
    clearance_bridge: float = 4.3  # above a road under a footbridge

    def apply(self, city):
        y = city.layers
        land, floor = city.land[..., None], city.floor[..., None]
        buried = np.where(city.reached[..., None], y <= floor, y + 1 <= land + .01)
        city.buried = np.where(city.deck[..., None], (y + .5 < land) | (y == floor) | (y + 1 <= city.bottom[..., None] + .01), buried)
        covers = (city.roof > 0) | city.lap  # what would come through the grass where Slopes has evened it out
        city.buried |= covers[..., None] & (y <= floor) & (y + 1 > city.deck_height[..., None] - .95)
        hem = city.hem[..., None] & (y <= floor) & (y + 1 > land)  # half a block or a whole one
        city.buried &= ~(hem & (y + np.where(city.table.half[city.blocks], .5, 1.) < city.deck_height[..., None] - .04))
        x, z = np.nonzero(~np.isnan(city.sill))
        city.buried[x, z, np.ceil(city.sill[x, z]).astype(int) - 1] = False

        city.level = np.where(city.deck, city.deck_height, city.land)
        level = city.level[..., None]
        above = (city.roof == 0) | np.isin(city.deck_cover, (Cover.ROAD, Cover.TRACK))  # not where the road runs through a hill
        room = (y > level - 1.2) & (y < level + np.where(city.over, self.clearance_bridge, self.clearance)[..., None]) & above[..., None]
        room |= (y > land - 1.2) & (y < land + self.clearance_below) & (city.deck & city.paved)[..., None]
        city.passage = city.road[..., None] & room  # trams of the model go too: the game puts up its own
        free = ~city.buried & ~city.passage
        city.solid &= free
        city.thin = (city.kind == Kind.THIN) & free
        city.hedge = (city.kind == Kind.LEAF) & free
        return f'{int(city.solid.sum())} solid blocks, {int(city.thin.sum())} thin ones'


@dataclasses.dataclass
class Rooms(Rule):
    """Fills in rooms, since nobody can look in: only air near the open sky stays, and that above ground one can walk on. Finds what can be seen."""
    table: ClassVar[str] = 'rooms'
    depth: int = 4  # how far in from the open sky air stays
    shop: float = 3.7  # up to this height above the ground a filled room is a shop

    def apply(self, city):
        y, land = city.layers, city.land[..., None]
        number = city.table.number
        solid = city.solid | city.hedge
        air = ~solid & (y + 1 > land)
        under_sky = ~np.logical_or.accumulate(solid[:, :, ::-1], 2)[:, :, ::-1]
        under_deck = city.deck[..., None] & (y < city.deck_height[..., None] - 1)
        open_air = air & (under_sky | under_deck | city.passage)
        for _ in range(self.depth):
            open_air = grids.grow(open_air) & air
        for ground, there in (city.land, city.reached), (city.level, city.deck):  # covered ways and arcades, on both layers
            ground = ground[..., None]
            ceiling = np.logical_or.accumulate(solid & (y + .5 > ground), 2)
            open_air |= air & (y + 1 > ground) & ~ceiling & there[..., None]
        self.open_halls(city, air, open_air)

        # a floor where one can look down to ground that nobody can reach
        foot = np.clip(np.floor(city.land + .5), 0, len(y) - 1).astype(int)
        bare = city.inside & (city.cover == Cover.NONE) & np.take_along_axis(open_air, foot[..., None], 2)[..., 0]
        city.cover = np.where(bare, Cover.STONE, city.cover)

        city.material = material = city.table.material[city.blocks]
        material[city.hedge] = number('hedge')
        filled = air & ~open_air & city.inside[..., None]
        material[filled] = number('dark')
        material[filled & (y - land < self.shop) & (y - land > -1)] = number('shop')
        solid |= filled
        seen = grids.grow(open_air) & solid
        material[solid & ~seen] = number('core')
        low_stairs = city.table.stairs[city.blocks] & (y < city.level[..., None] + 6)
        city.half = (city.table.half[city.blocks] | low_stairs) & seen
        city.solid = solid & (city.inside[..., None] | city.hedge)
        city.open_air = open_air | under_sky
        return f'{int(city.solid.sum())} solid blocks, {int(seen.sum())} of them seen; {int(bare.sum())} cells of floor laid'

    @staticmethod
    def open_halls(city, air, open_air):
        """Floors below the street that lie above each other keep the air up to their ceilings."""
        x, z, y = city.halls
        x, z = x - city.west, z - city.north
        while len(y):
            y = y + 1
            room = y < air.shape[2]
            x, z, y = x[room], z[room], y[room]
            room = air[x, z, y]
            x, z, y = x[room], z[room], y[room]
            open_air[x, z, y] = True


@dataclasses.dataclass
class Scraps(Rule):
    """The game has lamps, wires and signs of its own. What hangs over the roads goes, and so does anything small that is left in the air."""
    table: ClassVar[str] = 'scraps'
    size: int = 500  # blocks; what is bigger stays
    gap: float = 1.5  # what begins higher above the ground hangs in the air
    top: int = 120  # looks only this far up
    wires: tuple[float, float] = (3.5, 14.)  # height above a road where thin things go
    roadside: float = 16.  # metres from a road

    def apply(self, city):
        top = min(self.top, city.solid.shape[2])
        solid, thin = city.solid[..., :top], city.thin[..., :top]
        y, level = np.arange(top), city.level[..., None]
        thin &= ~(city.road[..., None] & (y > level + self.wires[0]) & (y < level + self.wires[1]))

        labels, count = ndi.label(solid | thin, np.ones((3, 3, 3)))
        size = np.bincount(labels.ravel(), minlength=count + 1)
        roadside = grids.distance_to(city.road) < self.roadside
        lamp = city.material[..., :top] == city.table.number('lamp')
        drop = np.zeros(count + 1, bool)
        for i, box in enumerate(ndi.find_objects(labels), 1):
            if box and size[i] <= self.size:
                drop[i] = self.is_scrap(labels[box] == i, box, city.level[box[:2]], roadside[box[:2]], lamp[box])
        gone = drop[labels]
        solid &= ~gone
        thin &= ~gone
        return f'{int(drop.sum())} scraps of {int(gone.sum())} blocks'

    def is_scrap(self, part, box, level, roadside, lamp):
        columns = part.any(2)
        lowest = np.where(part, np.arange(box[2].start, box[2].stop), np.inf).min(2)
        if (lowest - level)[columns].min() > self.gap:
            return True
        width = max(part.shape[:2])
        slender = part.shape[2] >= 4 and width < 14 and (part.sum() < 60 or (lamp & part).any())
        return slender and roadside[columns].any()  # a lamp or a sign by the road
