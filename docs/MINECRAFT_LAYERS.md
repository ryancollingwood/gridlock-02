# Minecraft worlds: tunnels, and places that lie over each other

How the converter in `tools/minecraft/` treats them today, what gets lost, and what could be done. **Nothing of the proposal is built.** Two trials were made outside the project to see whether it can work.

## Why it is difficult

A Minecraft world is full in all three directions. The land of a map is not: each cell has **one height of ground, and at most one deck over it**. A deck is a bridge, a street over an underpass, or since [the tunnel tool](BLOCKS_AND_LAND.md) the grass over a tunnel.

There is a second place to put things, though: **blocks**. A cell can have any number of runs of them, one above the other, and one can stand on them. So a third floor does not have to be land.

## What was measured

A small world was made up with six situations side by side. The number says how much of the floor that one can walk to in Minecraft is still there after converting. *Usual* is with the usual settings. *Tuned* has `roof` and `steep` under `[ground]` set for the hills, and the street marked `low`.

| | Situation | Where | Usual | Tuned | With both trials |
| --- | --- | --- | --- | --- | --- |
| A | A street through a hill | In the tunnel | 100% | 100% | 100% |
| | | On the hill | 99%, as blocks | 99%, as blocks over the tunnel | 99%, as **grass** |
| B | A footpath through a hill | In the tunnel | **0%** | 100% | 100% |
| | | On the hill | 100%, as blocks | 93%, as blocks over the tunnel | 93%, as **grass** |
| C | A street over a street | Below, above | 98%, 76% | 98%, 76% | 98%, 76% |
| D | A passage under a street, with stairs | Below, street | 100%, 100% | 100%, 100% | 100%, 100% |
| E | A station: a hall, and a platform below it | Hall | 100% | 100% | 100%, as blocks |
| | | Platform | **1%** | **1%** | **100%** |
| F | A footbridge over a street over a passage | Below, street, above | 100%, 100%, 68% | the same | the same |

- It counts whether there is a floor at that height with room above it. It does not say that one can walk from one floor to the next, or how it looks.
- The game's own code reads the files of both trials and finds 962 cells of tunnel roof. Nobody has walked there in the game yet.
- **Melbourne was not converted again.** Its Minecraft world is not in the repository.

## What goes wrong, and why

1. **A hill with a tunnel is no hill.** `Ground` finds one height for each cell. Where it finds the tunnel, the hill above stays a heap of blocks: in steps, without grass, and trees and streets cannot be put on it. Beside the tunnel the same hill is smooth land.
2. **High hills are not even looked at.** What reaches more than 7 m above the street counts as a roof (`roof` under `[ground]`), and what rises more than 2.6 m as no ground (`rise`). Both can be set by hand, but one has to know it.
3. **A tunnel for walkers through a hill gets lost without a word.** `Underpasses` looks for ways that lie at least 2.5 m below the street (`depth`), or below ground that was found. A tunnel at the height of the street, under a hill that was not found, is neither.
4. **Of several floors below the street only the highest stays.** The others are filled in.
5. **Every deck is paved.** `Roads.pave` gives all that is not a street the cover of a footway, also where grass lies over an underpass.
6. **Nothing says what was left out.** The log counts what was found. One has to go and look.

## The proposal

Each step is of use without the next one.

### 1. Say what is lost

After the last rule the converter walks through the Minecraft world once more, from the streets, and compares: which floors can one still stand on? It lists the places that are missing, by size, with their coordinates. This is the measurement from above, for any world. It takes a few seconds for a small world; for one as large as Melbourne that has not been measured.

### 2. Hills over tunnels become land

Trial 1, a new rule between `Underpasses` and `Slopes`. It walks on from the known ground to floors under the open sky. Where one lies over ground that was found already, the lower one stays the land and the upper one becomes a deck. A deck of grass, earth or stone keeps its cover, so the game takes it for the roof of a tunnel. Trees can stand on it, and streets can be drawn over it.

The rule finds hills by itself, but only beside ground that was found. So `roof` and `rise` also need better defaults, or have to follow from what a cell is covered with.

### 3. More than one floor below the street

Trial 2. The **lowest** floor becomes the land, and the floors between it and the street stay as blocks, with the air above them. No change to the map format, the game or the network is needed.

- **Against:** floors out of blocks are flat, and stairs between them are steps. Stairs of half a metre are too high to walk up in the game, one has to jump: see [SLOPED_BLOCKS.md](SLOPED_BLOCKS.md). Cars, passers-by and the police know only the land and the deck.
- So a street below the ground has to win over a lower floor for walkers, and be the land.

### 4. Streets on more than two levels: not now

Crossings with three streets above each other would need a list of any number of floors for each cell. That changes `CellMap`, `World::groundMel`, streets, traffic, drawing, all tools of the editor, the map file and the network. No map needs it so far. A footbridge as the third level works today, as blocks.

## What to watch

- **Melbourne must not change by accident.** The new rules have to be off for a city that does not ask for them. If Melbourne is converted again, its picture and `worldSum` change, and that is a decision of its own.
- `world.py` reads only the older Bedrock format. Worlds from Java and from newer Bedrock versions cannot be converted at all. For most people who want to bring a world of their own that matters more than any of the steps above.
- The converter has no tests. The made-up world with its six situations is small enough to become one.
