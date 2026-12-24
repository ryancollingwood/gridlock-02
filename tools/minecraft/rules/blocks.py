"""What each kind of block is."""
import dataclasses
from fnmatch import fnmatchcase
from typing import ClassVar

import numpy as np

from city import Cover, Kind

from .base import Rule


@dataclasses.dataclass
class Material:
    """A material of the game. One with a tint is glass."""
    name: str
    wall: int = 0x9a968c  # colour of an ordinary building made of it
    tint: int | None = None  # style of the windows of an ordinary building


@dataclasses.dataclass
class Paving:
    """What a block means when it lies on the ground. Without colours it holds for all of them."""
    block: str
    cover: Cover
    colours: list[str] | None = None


@dataclasses.dataclass
class Dyes:
    """The material of a dyed block, for each dye."""
    glass: dict[str, str]
    clay: dict[str, str]
    other: dict[str, str]


@dataclasses.dataclass
class BlockTable:
    """What each kind of block is: arrays with one entry for each."""
    materials: list[Material]
    kind: np.ndarray
    material: np.ndarray
    half: np.ndarray  # lower slabs
    stairs: np.ndarray
    cover: np.ndarray

    def number(self, name):
        """The number of a material."""
        return next(i for i, material in enumerate(self.materials) if material.name == name)


class BlockName:
    """A block such as 'minecraft:stone|stone_type=granite'."""
    def __init__(self, text):
        self.full = text.split(':')[-1]
        self.block, _, states = self.full.partition('|')
        self.states = dict(state.split('=', 1) for state in states.split(',') if state)
        self.dye = self.states.get('color')

    def fits(self, patterns):
        """Whether any of the patterns fits the block, or the block with its states. * stands for anything."""
        return any(fnmatchcase(self.block, p) or fnmatchcase(self.full, p) for p in patterns)


@dataclasses.dataclass
class Blocks(Rule):
    """Tells what each kind of block is. blocks.toml has the settings for all cities; a city adds its paving."""
    table: ClassVar[str] = 'blocks'
    materials: list[Material]
    water: list[str]
    nothing: list[str]
    leaves: list[str]
    logs: list[str]
    glass: list[str]
    thin: list[str]
    clay: list[str]
    exceptions: list[tuple[str, str]]  # pattern and material; the first that fits counts
    dyes: Dyes  # come next
    looks: list[tuple[str, str]]  # and then these, like exceptions
    covers: dict[str, list[str]]  # for grass, dirt and plaza
    paving: list[Paving] = dataclasses.field(default_factory=list)  # comes before covers

    def __post_init__(self):
        known = {material.name for material in self.materials}
        used = {name for _, name in self.exceptions + self.looks}
        for dyes in (self.dyes.glass, self.dyes.clay, self.dyes.other):
            used |= set(dyes.values())
        if used - known:
            raise ValueError('not in materials: ' + ', '.join(sorted(used - known)))
        for name in self.covers:
            if name.upper() not in Cover.__members__:
                raise ValueError(f'covers: there is no cover {name}')

    def apply(self, city):
        city.table = table = self.tabulate([BlockName(name) for name in city.names])
        city.kind = table.kind[city.blocks]
        return ', '.join(f'{int((city.kind == kind).sum())} {kind.name.lower()}' for kind in Kind)

    def tabulate(self, names):
        kinds = [self.kind_of(name) for name in names]
        solid = [kind in (Kind.SOLID, Kind.THIN) for kind in kinds]
        numbers = {material.name: i for i, material in enumerate(self.materials)}
        return BlockTable(
            materials=self.materials,
            kind=np.array(kinds, np.uint8),
            material=np.array([numbers[self.material_of(name, kind)] for name, kind in zip(names, kinds)], np.uint8),
            half=np.array([s and is_lower_slab(name) for name, s in zip(names, solid)]),
            stairs=np.array([s and 'stairs' in name.block for name, s in zip(names, solid)]),
            cover=np.array([self.cover_of(name) if s else Cover.NONE for name, s in zip(names, solid)], np.uint8))

    def kind_of(self, name):
        for kind, patterns in ((Kind.WATER, self.water), (Kind.AIR, self.nothing), (Kind.LEAF, self.leaves),
                               (Kind.LOG, self.logs), (Kind.SOLID, self.glass), (Kind.THIN, self.thin)):
            if name.fits(patterns):
                return kind
        return Kind.SOLID

    def material_of(self, name, kind):
        if kind in (Kind.AIR, Kind.WATER):
            return self.materials[0].name
        exception = first_fit(name, self.exceptions)
        if exception:
            return exception
        if name.fits(self.glass):
            return self.dyes.glass.get(name.dye, 'grey')
        if name.dye:
            dyes = self.dyes.clay if name.fits(self.clay) else self.dyes.other
            return dyes.get(name.dye, 'stone')
        return first_fit(name, self.looks) or 'stone'

    def cover_of(self, name):
        for paving in self.paving:
            if name.block == paving.block and (paving.colours is None or name.dye in paving.colours):
                return paving.cover
        return next((Cover[cover.upper()] for cover, patterns in self.covers.items() if name.fits(patterns)), Cover.WALK)


def first_fit(name, pairs):
    return next((material for pattern, material in pairs if name.fits([pattern])), None)


def is_lower_slab(name):
    return 'slab' in name.block and 'double' not in name.block and name.states.get('top_slot_bit') != '1'
