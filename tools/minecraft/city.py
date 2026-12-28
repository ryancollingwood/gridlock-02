"""What the rules work on: one city, from the blocks of the world to what the game needs."""
import dataclasses
import enum
import json
import os

import numpy as np

from config import Box, Place


class Kind(enum.IntEnum):
    """What a block is made for."""
    AIR = 0
    WATER = 1
    LEAF = 2
    LOG = 3
    THIN = 4  # fences, bars and the like
    SOLID = 5


class Cover(enum.IntEnum):
    """What lies on a cell of land. The numbers are those of enum LandCover in the game."""
    NONE = 0
    ROAD = 1
    WALK = 2
    PLAZA = 3
    GRASS = 4
    DIRT = 5
    WET = 6
    TRACK = 7
    STONE = 8


SOIL = Cover.GRASS, Cover.DIRT, Cover.STONE  # a deck of these is the roof of a tunnel to the game, and no bridge: CellMap::soil


class Side(enum.IntEnum):
    LEFT = 0
    RIGHT = 1


@dataclasses.dataclass
class Places:
    """[map.places]: what a map file needs besides the city. Places that are not given are made up, on a footway not far from the origin."""
    name: str = ''  # of the map; without one it is called by the prefix
    slogan: str = ''  # under the title
    drive: Side = Side.LEFT
    home: Place | None = None  # where a new game begins
    flat: Place | None = None  # the door of his home
    hospital: list[Place] = dataclasses.field(default_factory=list)
    police: list[Place] = dataclasses.field(default_factory=list)
    paint: list[Place] = dataclasses.field(default_factory=list)


@dataclasses.dataclass
class Map:
    """[map]: which part of the world is the city, and where it lies in the game."""
    source: str  # what the data is made from, for the remark at its top
    prefix: str  # what names in the data begin with: 'Mel' gives MelRoad, MEL_ROAD, melRoads() and materials MM_...
    area: Box
    levels: tuple[int, int]  # the lowest level that matters, and the first above that does not
    origin: Place  # becomes 0, 0 in the game
    sea: float  # the level that becomes height 0
    places: Places = dataclasses.field(default_factory=Places)  # only for a map file

    def __post_init__(self):
        if not self.levels[0] < self.levels[1]:
            raise ValueError('levels: the lowest comes first')


@dataclasses.dataclass
class Building:
    """An ordinary building, which the game puts up in its own style."""
    footway: float  # height of the footway in front of it
    height: float
    glass: int  # percent of the walls
    tint: int  # style of the glass
    wall: int  # colour, 0xrrggbb
    number: int  # parts of one building share it; it decides how the building looks
    outline: list  # (x, z, Facing of the wall from here to the next corner), the south wall first, then going east


class City:
    """Maps are arrays [x, z], volumes [x, z, y], one cell to the block. Heights count from the lowest level of the map.

    Each rule reads what earlier rules have found and adds its own. Names that are None are not known yet.
    """
    # what widen() puts into the cells it adds
    MAPS = dict(inside=False, reached=False, floor=0, land=np.nan, cover=Cover.NONE, river=False,
                deck=False, deck_height=0., roof=Cover.NONE, lap=False, bottom=np.nan, sill=np.nan,
                over=False, hem=False, raised=False)
    VOLUMES = dict(blocks=0, kind=Kind.AIR, solid=False, tree=False)

    def __init__(self, spec, names, blocks):
        self.spec = spec
        self.names = names  # of the kinds of block
        self.blocks = blocks  # the kind of block in every cell
        self.west, self.north = spec.area.west, spec.area.north  # the cell 0, 0
        # Blocks
        self.table = None  # what each kind of block is, see BlockTable
        self.kind = None  # Kind of every cell
        self.inside = None  # the ground plan of the model
        # FindTrees
        self.tree = None  # wood and leaves of trees
        self.solid = None  # what is solid; from Standing on without the ground, from Rooms on with rooms filled in
        # Ground, Water, Bridges, Underpasses, Hills, Slopes, Surroundings
        self.street = None  # height of the roads near by
        self.open = None  # places under the open sky, or not far from it
        self.reached = None  # ground one can walk to from the roads
        self.floor = None  # index of the block one stands on there
        self.land = None  # height of the ground, under a deck that of the lower layer
        self.cover = None  # Cover of the land
        self.water = None  # index of the highest water, or -1
        self.river = self.pond = None
        self.river_bed = 0.
        self.deck = None  # where there is a second layer: bridges and the ground over tunnels
        self.under_deck = None  # height of the ground below the deck; nan is water
        self.deck_height = None
        self.roof = None  # Cover of the decks that are roofs of tunnels, out of SOIL; NONE elsewhere
        self.lap = None  # ground beside such a way, over which the deck reaches: the wall of the way rises within these cells
        self.bottom = None  # height of the floor below a deck as it was built, nan where Slopes has left it alone
        self.raised = None  # ground higher above the roads than it might be if it were not grass or earth
        self.sill = None  # height of the block floors that end in a cell of land, nan elsewhere: there one steps from the one onto the other
        self.over = None  # where a way of blocks leads over the ground, such as a footbridge
        self.hem = None  # the edge of a deck or of the land beside such a way: blocks go on below it, for the game cuts the corners of blocks
        self.spans = None  # the decks that Bridges has found
        self.tunnel = self.guessed = None  # those of them over a tunnel; and where it was filled in without having found room below
        self.halls = None  # places x, z (in blocks) and y of floors below the street, which may lie above each other
        self.outside = None  # the made-up surroundings
        # Roads
        self.nodes = {}  # name -> place, in blocks
        self.node_heights = {}
        self.pieces = []  # RoadPiece
        self.road = None  # carriageways
        self.tramway = None  # the part of them with tracks
        self.deck_cover = None
        # Standing, PlantTrees, Rooms
        self.level = None  # height of what one sees from above: the deck, or else the land
        self.buried = self.passage = None  # volumes: part of the ground; kept clear above and below roads
        self.thin = self.hedge = None
        self.trees = []  # (x, z, height, radius), x and z as cells
        self.material = None  # number of the material of every cell
        self.half = None  # cells that are filled to half of their height
        self.open_air = None  # what can be seen from outside
        # Buildings, Backdrop
        self.buildings = []
        self.backdrop = []  # BackdropBox

    @classmethod
    def load(cls, folder, spec):
        """Reads what world.py has written."""
        with open(os.path.join(folder, 'mm.json'), encoding='utf-8') as file:
            names = json.load(file)['names']
        blocks = np.load(os.path.join(folder, 'mm.npy'), mmap_mode='r')
        west, north, east, south = spec.area
        low, high = spec.levels
        return cls(spec, names, np.asarray(blocks[west:east, north:south, low:high]))

    @property
    def size(self):
        return self.blocks.shape[:2]

    @property
    def layers(self):
        return np.arange(self.blocks.shape[2])

    @property
    def x(self):
        """The x of every cell in blocks, to go with z in a map."""
        return np.arange(self.size[0])[:, None] + self.west

    @property
    def z(self):
        return np.arange(self.size[1])[None, :] + self.north

    @property
    def paved(self):
        return np.isin(self.cover, (Cover.ROAD, Cover.TRACK))

    def height_of(self, level):
        """A level of the world as a height."""
        return level - self.spec.levels[0]

    def cell(self, x, z):
        return int(round(x - self.west)), int(round(z - self.north))

    def nearest_cell(self, x, z):
        """The same, but never outside the map."""
        i, j = self.cell(x, z)
        return min(max(i, 0), self.size[0] - 1), min(max(j, 0), self.size[1] - 1)

    def window(self, box):
        """The box as slices of a map."""
        return (slice(int(box.west - self.west), int(box.east - self.west)),
                slice(int(box.north - self.north), int(box.south - self.north)))

    def widen(self, margin):
        """Adds a margin of empty cells all round."""
        sides = (margin, margin), (margin, margin)
        for name, value in self.MAPS.items():
            setattr(self, name, np.pad(getattr(self, name), sides, constant_values=value))
        for name, value in self.VOLUMES.items():
            setattr(self, name, np.pad(getattr(self, name), (*sides, (0, 0)), constant_values=value))
        self.west -= margin
        self.north -= margin
