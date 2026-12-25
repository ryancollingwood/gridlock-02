"""The made-up city beyond the edge of the model, so that streets do not end in nothing."""
import dataclasses
from typing import ClassVar

import numpy as np
from scipy import ndimage as ndi

import grids
from city import Cover
from config import Box, Place

from .base import Rule

ROW = 38  # metres from one row of buildings to the next


@dataclasses.dataclass
class BackdropBox:
    x: float  # its middle, in blocks
    z: float
    half_width: float
    half_depth: float
    angle: float
    ground: float
    height: float
    look: int
    row: int


@dataclasses.dataclass
class Backdrop(Rule):
    """Puts rows of boxes along lines. They keep off the model, the river and whatever is to stay free."""
    table: ClassVar[str] = 'backdrop'
    seed: int = 1
    rows: int = 8
    lines: list[tuple[Place, Place]] = dataclasses.field(default_factory=list)  # the city is on the right-hand side, going from the first place to the second
    free: list[Box] = dataclasses.field(default_factory=list)
    grass: list[Box] = dataclasses.field(default_factory=list)  # surroundings that are green
    river_bank: int = 9

    def apply(self, city):
        random = np.random.default_rng(self.seed)
        taken = city.inside | ndi.binary_dilation(city.river, iterations=self.river_bank) | (city.cover == Cover.WET)
        for start, end in self.lines:
            for row in range(self.rows):
                city.backdrop += self.build_row(city, taken, random, np.array(start, float), np.array(end, float), row)
        green = city.outside & grids.in_boxes(city.x, city.z, self.grass) & (city.cover != Cover.WET)
        city.cover = np.where(green, Cover.GRASS, city.cover)
        return f'{len(city.backdrop)} boxes'

    def build_row(self, city, taken, random, start, end, row):
        """The rows further out are longer, and their buildings bigger."""
        length = np.hypot(*(end - start))
        along = (end - start) / length
        out = np.array((-along[1], along[0]))
        offset = 6 + row * ROW + (6 if row else 0)
        extra = offset * .9 if row else 0.
        at = -extra
        while at < length + extra:
            width = random.uniform(15, 30) if row < 2 else random.uniform(22, 38)
            depth = random.uniform(20, 27)
            if at + width > length + extra + 6:
                break
            middle = start + along * (at + width / 2) + out * (offset + depth / 2)
            at += width + (0 if random.random() < .8 else 3)
            if not self.is_free(city, taken, middle, along * width / 2, out * depth / 2):
                continue
            height = random.uniform(11, 26) if row == 0 else random.uniform(14, 60)
            if random.random() < (.10 if row == 0 else .25):  # a tower
                height *= random.uniform(1.6, 3.2)
            yield BackdropBox(*middle, width / 2, depth / 2, np.arctan2(along[1], along[0]),
                              city.land[city.nearest_cell(*middle)], height, int(random.integers(0, 256)), row)

    def is_free(self, city, taken, middle, half_width, half_depth):
        """Looks at nine places of the box."""
        for u in (-1, 0, 1):
            for v in (-1, 0, 1):
                x, z = middle + half_width * u + half_depth * v
                i, j = city.cell(x, z)
                on_map = 0 <= i < city.size[0] and 0 <= j < city.size[1]
                if (on_map and taken[i, j]) or grids.in_boxes(x, z, self.free):
                    return False
        return True
