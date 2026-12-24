"""Ordinary buildings: found in the model and taken out of it, so that the game can put up its own kind in their place."""
import dataclasses
from typing import ClassVar


from config import Box

from .angled import AngledRule
from .base import Rule
from .square import SIDES, SquareRule


@dataclasses.dataclass
class Landmark:
    name: str
    box: Box


@dataclasses.dataclass
class SquareArea:
    """A part of the city where buildings are made of rectangles."""
    box: Box
    avenues: list[str] = dataclasses.field(default_factory=list)  # sides of the box that lie on a wide street: north, east, south, west

    def __post_init__(self):
        if set(self.avenues) - set(SIDES):
            raise ValueError('avenues: expected any of ' + ', '.join(SIDES))


@dataclasses.dataclass
class Buildings(Rule):
    """A building is a patch of roof of about one height. Landmarks, and buildings without a simple outline, stay as they were built."""
    table: ClassVar[str] = 'buildings'
    landmarks: list[Landmark] = dataclasses.field(default_factory=list)
    square: list[SquareArea] = dataclasses.field(default_factory=list)
    angled: list[Box] = dataclasses.field(default_factory=list)  # where they get the convex outline round them
    square_rule: SquareRule = dataclasses.field(default_factory=SquareRule)
    angled_rule: AngledRule = dataclasses.field(default_factory=AngledRule)

    def apply(self, city):
        keep = [landmark.box for landmark in self.landmarks]
        # Parts of one building share a number. It only decides how the building looks, so it does no harm that two areas may use the same one.
        first = 0
        for area in self.square:
            city.buildings += self.square_rule.take(city, area.box, area.avenues, keep, first)
            first += 1000
        for box in self.angled:
            city.buildings += self.angled_rule.take(city, box, keep, first)
            first += 1000
        return f'{len(city.buildings)} buildings'
