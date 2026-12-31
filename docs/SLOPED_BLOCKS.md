# Options: smooth slopes that travel with blocks

Blocks are 1 x 1 m and half a metre high, so a ramp out of them is a flight of stairs. *Slope* with **;** builds one, see [BLOCKS_AND_LAND.md](BLOCKS_AND_LAND.md). It looks smooth, but on foot one gets up it only by jumping. A truly smooth slope is possible today only as a **shape** of the level (**3**), and that does not come along with blocks. This page compares ways to change that. **Nothing of it is built.**

## Why a shape does not come along

A game world is kept in two files:

| | The map (`.map`) | The level (`.txt`) |
| --- | --- | --- |
| What is in it | The place itself: land, water, streets, houses, trees, **blocks** | What was put on it: **shapes**, skate pieces, props, decals, jobs, people |
| How it is kept | A grid of cells | A list of things, each with its place |
| Used by | Any number of levels | Itself |

*Copy a box* and *Kept parts* read the grid of the map (`BlockPart`). A shape is not in that grid. So today:

- **Copying, moving or keeping a building leaves its sloping roof behind.** So does a `.part` file that is given to somebody else.
- **Cut, Paint, Everywhere and Floating blocks do not see it.** If the blocks below are cut away, the shape hangs in the air.
- **Another level on the same map does not have it.**
- **Undo is separate.** The map and the level each have steps of their own.

It does travel to other players while they play together, and it is saved with the level.

**What one can do today:** choose several shapes and press **F**. They become an object, which is in the catalogue in other levels, too. So the sloping roof can be kept as an object and the blocks as a part. They are two things to put down, one after the other.

## What a block is

`CellMap::Run` says: from this height to that one, of this material. The material is a byte, and 32 values of it are used. Files and parts refuse any other value. What one sees is evened out by `MelRound`. What one stands on (`melSolids`) is flat boxes.

## The options

### A. Kept parts carry shapes as well

A part gets a second list: the shapes that lie in the box, with places counted from its corner. Putting it down adds blocks to the map and shapes to the level.

- **For:** no new map format, no new drawing, no new collision. Every kind of shape comes along, not only slopes.
- **Against:** it is one click and two changes, one in the map and one in the level, so undo and refusals have to join them. Mirroring needs mirrored outlines. A map given away without its level still has no slopes, and scripts that work on the map alone cannot put them down.

### B. A slope is a kind of block

The top half metre of a run gets a form: it leans to north, east, south or west, and so many cells long (1, 2 or 4). Three bits of the material byte are free, but 4 directions x 3 lengths and the place within the length need more, so it would be a byte of its own.

- **For:** everything that handles blocks can carry it: copy, keep, move, undo, cut, scripts, the network, other levels.
- **Against:** the most work. A new version of the map file and of parts (old ones stay readable), turning and mirroring of the form, drawing, a wedge for the feet, wheels, cars and bullets, and a decision in every tool about what happens to a slope when it is half cut. Only four directions and a few steepnesses.

### C. A list of slopes in the map

The map keeps a list of leaning pieces beside its houses and trees: an outline and a leaning plane. `SOL_WEDGE` and `SOL_ROOF` are bodies of that kind already.

- **For:** any direction and steepness; it belongs to the map, so other levels and people have it.
- **Against:** it is not in the grid, so copy, cut and undo have to learn about it one by one. That is the trouble of today, only in another file.

### D. Stairs that are ridden as a slope

Nothing is stored. Where tops of blocks go up by half a metre from cell to cell, the body becomes a wedge, as the picture is evened out already.

- **For:** no new format at all. Whatever *Slope* builds is portable at once, also in parts and maps that exist.
- **Against:** real stairs in Melbourne would become ramps, and the city would no longer play as before. So it has to be switched on, for a map or for a material. Slopes at angles between the four directions stay rough. At one half metre to each metre it is a slope of 27 degrees; a flatter one has treads of several cells, and the rule has to find where each begins and ends.

## Side by side

| | A. Parts carry shapes | B. A kind of block | C. A list in the map | D. Stairs ridden as a slope |
| --- | --- | --- | --- | --- |
| Comes along when blocks are copied or kept | Yes | Yes | Only with extra work | Yes |
| In the map without the level | No | Yes | Yes | Yes |
| Cut, paint, undo work on it | No | Yes | Only with extra work | Yes |
| Directions, steepness | Any | Four, a few | Any | Four, whatever stairs give |
| New file format | Parts | Map and parts | Map and parts | None, or one switch |
| Risk for Melbourne as it is | None | Small | Small | **Large** unless switched on |
| Work | Medium | Large | Large | Medium |

## Recommendation

1. **A first,** if the wish is to keep a building with its sloping roof and put it down again. It is the smallest change that does it, and it also brings awnings, domes and every other shape.
2. **B later,** if slopes should be blocks like any other, above all for maps that are given away or made by scripts. It costs the most and is the only one without exceptions.
3. **D is worth a trial** on a scratch map before B: it would show how riding on slopes out of blocks feels, and it would make what *Slope* builds today walkable.
4. **Not C.**

## To be decided by the owner

- Is it about **buildings that are kept and used again** (A), or about **maps that are complete without a level** (B)?
