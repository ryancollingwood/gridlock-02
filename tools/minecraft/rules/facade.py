"""What both ways of finding buildings share: the part of the city they look at, and the looks of a wall."""
import enum

import numpy as np
from scipy import ndimage as ndi

import grids


class Facing(enum.IntEnum):
    """What a wall looks at. The numbers are those of enum Face in 04_lot_plans.inc."""
    PARTY = 0  # a neighbour
    REAR = 1  # a lane or a yard
    STREET = 2
    AVENUE = 3  # a wide street
    INNER = 4  # another part of the same building


class Window:
    """The maps of a part of the city. They are views: what is changed here is changed in the city."""
    def __init__(self, city, box, landmarks):
        part = city.window(box)
        self.city = city
        self.west, self.north = int(box.west), int(box.north)
        self.solid, self.thin, self.material = city.solid[part], city.thin[part], city.material[part]
        self.ground, self.cover = city.level[part], city.cover[part]
        self.road, self.deck = city.road[part], city.deck[part]
        self.size = self.road.shape
        self.roof = (grids.highest(self.solid, -1) + 1).astype(float)
        self.landmark = np.zeros(self.size, bool)
        for west, north, east, south in landmarks:
            self.landmark[max(0, int(west) - self.west):max(0, int(east) - self.west),
                          max(0, int(north) - self.north):max(0, int(south) - self.north)] = True

    def even_roof(self, built):
        """The roof without chimneys and gaps, 0 where nothing is built."""
        return np.where(built, ndi.median_filter(np.where(built, self.roof, 0), 5), 0)

    def clear(self, where):
        self.solid &= ~where[..., None]
        self.thin &= ~where[..., None]

    def ground_at(self, x, z):
        """The height of the ground, or of the nearest ground inside the window."""
        return self.ground[min(self.size[0] - 1, max(0, x)), min(self.size[1] - 1, max(0, z))]


def count_materials(solid, material, ground, top):
    """How much of each material the walls show between the shops and the edge of the roof. solid, material: the columns of the walls."""
    y = np.arange(solid.shape[1])
    walls = solid & (y > ground + 5) & (y < top - 1)
    return np.bincount(material[walls], minlength=256).astype(float)


def looks(table, counts):
    """The share of glass in percent, the style of the glass, and the colour of the wall."""
    counts = counts.copy()
    counts[[table.number(name) for name in ('core', 'shop', 'lamp', 'hedge')]] = 0
    glass = [i for i, material in enumerate(table.materials) if material.tint is not None]
    share = counts[glass].sum() / max(1, counts.sum())
    tint = table.materials[glass[int(np.argmax(counts[glass]))]].tint
    counts[glass] = 0
    wall = int(np.argmax(counts)) if counts.sum() else table.number('stone')
    return int(round(share * 100)), tint, table.materials[wall].wall
