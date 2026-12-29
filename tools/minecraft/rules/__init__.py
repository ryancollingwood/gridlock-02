"""The rules, in the order in which they are applied."""
from .backdrop import Backdrop
from .blocks import Blocks
from .buildings import Buildings
from .lost import Lost
from .roads import Roads
from .standing import Rooms, Scraps, Standing
from .terrain import Bridges, Ground, Hills, Slopes, Surroundings, Underpasses, Walls, Water
from .trees import FindTrees, PlantTrees

RULES = [Blocks, FindTrees, Ground, Water, Bridges, Underpasses, Hills, Slopes, Surroundings, Roads, Walls, Standing, PlantTrees, Rooms, Lost, Buildings,
         Scraps, Backdrop]
