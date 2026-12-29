"""Trees: found in the model, taken out of it, and planted again as trees of the game."""
import dataclasses
from typing import ClassVar

import numpy as np
from scipy import ndimage as ndi
from scipy.spatial import cKDTree

import grids
from city import Cover, Kind

from .base import Rule

TOUCHING = np.ones((3, 3, 3))  # cells that share a corner belong together


@dataclasses.dataclass
class FindTrees(Rule):
    """A mass of wood and leaves is a tree when enough of it is leaves. Other wood is building."""
    table: ClassVar[str] = 'find_trees'
    leaves: float = .3  # share of leaves in a tree

    def apply(self, city):
        leaf = city.kind == Kind.LEAF
        labels, count = ndi.label(leaf | (city.kind == Kind.LOG), TOUCHING)
        size = np.bincount(labels.ravel(), minlength=count + 1)
        share = np.bincount(labels[leaf], minlength=count + 1) / np.maximum(1, size)
        share[0] = 0
        city.tree = share[labels] > self.leaves
        city.solid = (city.kind == Kind.SOLID) | ((city.kind == Kind.LOG) & ~city.tree)
        return f'{int((share > self.leaves).sum())} masses of leaves'


@dataclasses.dataclass
class PlantTrees(Rule):
    """A tree stands where a trunk meets the ground, and wherever there is much crown without a trunk near."""
    table: ClassVar[str] = 'plant_trees'
    trunk_gap: float = 2.6  # a trunk begins at most this far above the ground
    spacing: float = 6.  # between trees that are made up for a crown without a trunk
    lowest_crown: float = 3.2  # such a crown reaches at least this high
    reach: float = 8.  # of a crown from its trunk
    height: tuple[float, float] = (2.5, 24.)  # smaller ones are left out, higher ones cut down
    radius: tuple[float, float] = (1.5, 8.)

    def apply(self, city):
        foot = np.where(city.roof > 0, city.level, city.land)  # trees grow on the roof of a tunnel, but not on a bridge
        barred = city.deck & (city.roof == 0)
        leaves = city.tree & (city.kind == Kind.LEAF) & ~city.buried
        top = grids.highest(leaves, -1) + 1
        crown = np.argwhere(leaves.any(2))
        places = self.trunks(city, foot, barred)
        self.add_missing(city, places, crown, top, foot, barred)
        if places:
            distance, owner = cKDTree(np.array(places)).query(crown)
        else:
            distance, owner = np.full(len(crown), np.inf), np.zeros(len(crown), int)
        for i, (x, z) in enumerate(places):
            own = crown[(owner == i) & (distance < self.reach)]
            if len(own) < 4:
                continue
            height = top[own[:, 0], own[:, 1]].max() - foot[int(x), int(z)]
            if height > self.height[0]:
                city.trees.append((x, z, min(height, self.height[1]), np.clip(np.sqrt(len(own) / np.pi), *self.radius)))
        self.keep_hedges(city, crown[distance < self.reach + 1])
        return f'{len(city.trees)} trees, {int(city.hedge.sum())} blocks of hedge'

    def trunks(self, city, ground, barred):
        """The middle of the foot of every trunk."""
        trunk = city.tree & (city.kind == Kind.LOG) & ~city.buried
        lowest = np.where(trunk.any(2), np.argmax(trunk, 2), np.inf)
        foot = (lowest - ground < self.trunk_gap) & (city.reached | city.outside) & ~city.road & ~barred
        labels, count = ndi.label(foot, np.ones((3, 3)))
        return [tuple(place) for place in ndi.center_of_mass(foot, labels, range(1, count + 1))] if count else []

    def add_missing(self, city, places, crown, top, ground, barred):
        if places:
            crown = crown[cKDTree(np.array(places)).query(crown)[0] > self.spacing - .5]
        taken = np.array(places).reshape(-1, 2)
        highest_first = crown[np.argsort(-top[crown[:, 0], crown[:, 1]])]
        for x, z in highest_first:
            if ((taken - (x, z)) ** 2).sum(1).min(initial=np.inf) <= self.spacing ** 2:
                continue
            free = (city.reached[x, z] or city.outside[x, z]) and not city.road[x, z] and not barred[x, z]
            if free and city.cover[x, z] != Cover.WET and top[x, z] - ground[x, z] > self.lowest_crown:
                places.append((float(x), float(z)))
                taken = np.vstack([taken, places[-1]])

    @staticmethod
    def keep_hedges(city, planted):
        """Leaves that belong to no tree are hedges. Single ones go."""
        gone = np.zeros(city.size, bool)
        gone[planted[:, 0], planted[:, 1]] = True
        city.hedge &= ~(city.tree & gone[..., None])
        for box in ndi.find_objects(city.hedge.astype(np.uint8)):  # one box round all of them
            around = tuple(slice(max(0, side.start - 1), side.stop + 1) for side in box)
            hedge = city.hedge[around]
            hedge &= ndi.uniform_filter(hedge.astype(np.float32), 3) > .25
