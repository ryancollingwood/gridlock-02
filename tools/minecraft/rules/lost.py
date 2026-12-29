"""Says what of the world one can no longer walk on."""
import dataclasses
from typing import ClassVar

import numpy as np
from scipy.sparse import csgraph

import grids
from city import Cover, Kind

from .base import Rule
from .terrain import Ground, Underpasses


@dataclasses.dataclass
class Lost(Rule):
    """Walks through the world as it was built, and looks which of its floors are still there. It changes nothing.

    Rooms at street level and above are left out: those are filled in on purpose. It comes before Buildings, which puts up others in place of some.
    """
    table: ClassVar[str] = 'lost'
    size: int = 20  # cells; smaller places are not listed
    most: int = 12  # places in the list, the largest first
    above: float = 20.  # looks so far up from the street, and on hills
    depth: float = 2.5  # what lies this far below the street is below it
    step: float = 1.01  # from one cell to the next
    near: float = 1.6  # a floor may have moved so far up or down

    def apply(self, city):
        edge = (city.size[0] - city.street.shape[0]) // 2  # Surroundings has widened the map since
        part = tuple(slice(edge, edge + count) for count in city.street.shape)
        kind = city.kind[part]
        solid = (kind == Kind.SOLID) | ((kind == Kind.LOG) & ~city.tree[part])
        roof = grids.highest(solid, 0)
        blocks = city.blocks[part]
        soil = np.isin(city.table.cover[np.take_along_axis(blocks, roof[..., None], 2)[..., 0]], (Cover.GRASS, Cover.DIRT))
        standing = Ground.standing_room(solid, kind) & city.inside[part][..., None]
        standing &= (city.layers < city.street[..., None] + self.above) | (soil[..., None] & (city.layers >= roof[..., None]))
        x, z, y = places = np.nonzero(standing)
        surface = y + np.where(city.table.half[blocks[places]], .5, 1.)
        ways = Underpasses(step=self.step)
        links = ways.links(places, surface, standing.shape)
        order, _ = ways.walk(links, city.reached[part][x, z] & (city.floor[part][x, z] == y))
        found = np.zeros(len(x), bool)
        found[order] = True

        below = surface < city.street[x, z] - self.depth
        hill = soil[x, z] & (y < roof[x, z])
        counts = found & (below | hill | (y >= roof[x, z]))
        kept = self.kept(city, x + edge, z + edge, surface)
        lost = np.flatnonzero(counts & ~kept)
        note = f'{100 * (counts & kept).sum() / max(1, counts.sum()):.1f}% of {int(counts.sum())} cells one can walk on are still there'
        if not len(lost):
            return note
        _, group = csgraph.connected_components(links[lost][:, lost], directed=False)
        size = np.bincount(group)
        listed = [i for i in np.argsort(-size, kind='stable') if size[i] >= self.size]
        for i in listed[:self.most]:
            cells = lost[group == i]
            one = cells[np.argmin((x[cells] - x[cells].mean()) ** 2 + (z[cells] - z[cells].mean()) ** 2)]
            where = 'below the street' if below[one] else 'under a hill' if hill[one] else 'in the open'
            west, north = city.west + edge, city.north + edge
            note += f'\n    lost: {size[i]} cells {where}, about x {x[one] + west}, z {z[one] + north}, level {y[one] + city.spec.levels[0]}'
        if len(listed) > self.most:
            note += f'\n    and {len(listed) - self.most} more places'
        return note

    def kept(self, city, x, z, surface):
        """Whether one can stand there on the land, on the deck, or on blocks."""
        top = city.solid.shape[2] - 1

        def free(height):
            foot = np.clip(np.floor(height + .6).astype(int), 0, top)
            return ~(city.solid[x, z, foot] | city.solid[x, z, np.minimum(foot + 1, top)])

        land, deck, over = city.land[x, z], city.deck[x, z], city.deck_height[x, z]
        on_land = (np.abs(land - surface) < self.near) & (~deck | (over - land > 2.7)) & free(land)
        on_deck = deck & (np.abs(over - surface) < self.near) & free(over)
        foot = np.clip(np.ceil(surface).astype(int) - 1, 0, top)
        return on_land | on_deck | (city.solid[x, z, foot] & (surface > land) & free(surface))
