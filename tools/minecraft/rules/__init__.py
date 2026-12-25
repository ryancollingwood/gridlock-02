"""The rules, in the order in which they are applied."""
from .backdrop import Backdrop
from .blocks import Blocks
from .buildings import Buildings
from .roads import Roads
from .standing import Rooms, Scraps, Standing
from .terrain import Bridges, Ground, Slopes, Surroundings, Underpasses, Water
from .trees import FindTrees, PlantTrees

RULES = [Blocks, FindTrees, Ground, Water, Bridges, Underpasses, Slopes, Surroundings, Roads, Standing, PlantTrees, Rooms, Buildings, Scraps,
         Backdrop]
