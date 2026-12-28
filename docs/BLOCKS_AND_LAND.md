# Block tools on land, land tools on blocks, and tunnels

**Built,** on 2026-12-27: the switch, all that is marked so in the tables, and a tool for tunnels.

What both share already is in [SHARED_TOOLS_PLAN.md](SHARED_TOOLS_PLAN.md): steps, undo, the network, scripts, and copying and keeping parts. Smooth slopes that travel with blocks are not built: the options are in [SLOPED_BLOCKS.md](SLOPED_BLOCKS.md).

## The switch

- **A block tool works on blocks and a land tool on land.** **;** turns that round for the tools in use.
- **It goes back by itself** when he goes on to a tool of the other family, or stops building the map. Otherwise he comes back later and changes the wrong thing.
- **He sees it.** The inspector says *Works on: Land* or *Blocks* for every tool that can do both, and the outline is blue instead of green while it is turned round.
- A tool that has no meaning for the other one says so and stays as it is.
- With a part or a piece of land in the hand, **;** keeps that, as before.

## What is different about them

| | Land | Blocks |
| --- | --- | --- |
| How it is stored | One height for each cell of 1 x 1 m | Any number of pieces above each other in each cell |
| Heights | Steps of 1/32 m, from -20 to 200 m | Steps of half a metre, from the lowest level of the map (`Y0`) up to 256 m above it |
| Holes, caves, overhangs | Not in the land itself. *Tunnel* puts a roof over a cut | Yes |
| A wall | A steep slope, 1 m wide: heights are joined from the middle of one cell to that of the next | Upright |
| What it is made of | Grass, earth, paving, stone, water | 31 materials |

**So the rule for land is: a tool sets how high the ground is, and never what is inside it.**

## Block tools on land

| Tool | On blocks | On land | State |
| --- | --- | --- | --- |
| **Cut a box, Cut a round** | All in it goes | The ground in it goes down to the bottom of the box: a pit, a trench, a terrace in a hillside. It takes away as much above the cross as below it, and is refused if ground would still be left above | **Built** |
| **Add a box, Add a round** | Fills the air in it | The ground in it comes up to the top of the box: a platform, a bank. It always begins at the ground, so nothing floats | **Built** |
| **Single blocks** | Adds or erases one, or a row | One cell goes up or down by a metre, with **Shift** by half. Each cell once while the button is held | **Built** |
| **Paint blocks, a box, a round** | Another material | Another ground: grass, earth, paving or stone. **[ ]** goes through those four | **Built** |
| **Everywhere on the map** | One material becomes another | One kind of ground becomes another. Streets and water stay | **Built** |
| **Paint blocks that touch** (a material) | All that touches, of one material | All ground of one kind that touches, up to 60,000 m² | **Built** |
| **Copy a box, Kept parts** | | *Copy land*, *Kept land* | **Built** |
| **Copy a round** | | A round piece of land. The soft edge of *Copy land* does nearly the same | Not needed |
| **Copy a structure** | Finds where it ends by itself | A hill has no end that could be found | No meaning |
| **Move a part** (**F**) | It goes where it was | What would be left there? Copy, then *Level* | Not suggested |
| **Close a hole** | Fills it with what is round it | A pit is filled up to its rim, where water would run out of it | **Built** |
| **Floating blocks** | Finds them | Land cannot float | No meaning |
| **Houses, One house** | | They are neither blocks nor land | No meaning |

## Land tools on blocks

| Tool | On land | On blocks | State |
| --- | --- | --- | --- |
| **Slope** | A ramp from A to B | Blocks are filled up or cut down to the line. It comes out as stairs of half a metre | **Built** |
| **Level** | Everything to one height | A flat top: what is higher is cut off, what is lower is filled up | **Built** |
| **Raise** | Up, softly | A layer of half a metre at a time on top, in the material that is there | **Built** |
| **Dig** | Down, softly | The same, from the top | **Built** |
| **Smooth** | Evens out | Tops go towards those beside them, in steps of half a metre. Good for rocks out of blocks, bad for roofs | **Built** |
| **Grass, Earth, Paving, Stone** | Another ground | *Paint a round* with a material does this. Blocks have no grass or earth | Built, as another tool |
| **Water, Puddle** | | They lie on the ground | No meaning |
| **Angular edge, Curved edge, Fade, Merge, Edging, Stepped edge** | How two paints meet | The same brush does both at once, and the seam between them | **Built** |
| **Copy land, Kept land** | | *Copy a box*, *Kept parts* | **Built** |
| **Roads, Footpath, Bridge deck** | | Roads and decks have heights of their own already | No meaning |

## How two paints meet

Six brushes under **5**, below the paints. They go over the edge between two grounds, two materials, or the one and the other. Hold the button to paint, hold **X** to make the edge angular again, **U O** changes the width.

| Brush | What the edge looks like |
| --- | --- |
| **Angular edge** | Steps become straight lines, and right angles stay. Every edge is like that until somebody paints it |
| **Curved edge** | The same with round corners, about 3 m wide |
| **Fade** | One fades into the other over up to 4 m. A narrower brush gives a narrower one |
| **Merge** | They grow into each other in patches, as grass does over old paving |
| **Edging** | A row of dark stone, 28 cm wide, runs between them |
| **Stepped edge** | Every cell keeps its corners |

- **Only the picture changes.** Steps, wheels and sounds follow the cells as before.
- **It belongs to the place,** and not to what lies there. So it can be painted first, and it stays when the paint changes.
- **It comes along** when land or blocks are copied, moved, turned or kept for other maps. Land brings it with its grass and paving, and replaces what was chosen there; *the heights alone* leave it. Blocks bring it where their top is in the piece, and add it to what is there. What is moved leaves none behind.
- **Kept files:** those from before can still be read. A file of a piece with such edges is damaged to programs from before.
- **On blocks** it is about the tops that one walks on. *Fade*, *Merge* and *Edging* need both sides to be nearly level, with a lip of at most 30 cm. A flush edge looks best, because a lip still shows its side.
- **Not** on water, glass, lamps, steep banks, or the floor below a deck or a tunnel. *Curved* and *Stepped edge* work on such a floor.
- **From far away,** where whole tiles are drawn more coarsely, and in mirrors, edges are hard.
- **Programs from before** refuse a map that has any of these.

## Tunnels

*Tunnel* is under **5**, beside *Slope*. The first click says where its floor begins, the second one where it ends. **U O** changes the width, 3 to 24 m, and **[ ]** the floor. **Space** locks the height of the floor and **G H** changes it. Before the second click the inspector says how many metres will lie below the ground, or why it cannot be.

- **How it works:** the floor becomes the land, and the ground above it becomes a deck, like that of a bridge, with the same grass on it. `CellMap::roofAt` tells the two apart by what lies on the deck: grass, earth or stone.
- **5.4 m of ground are needed above the floor:** 4.5 m of room and a roof of 0.9 m. Where there is less somewhere across it, it is an open cut. So the entrances come by themselves.
- **Streets:** one that is drawn into it afterwards runs through, with its traffic, if the tunnel is wide enough: 10 m for a lane, 12 m for a street, 16 m for a wide street, 24 m for an avenue. One that comes over the hill runs on the roof.
- **Tunnels can cross** at the same height. **One above another is not possible:** a cell has one ground and one deck.
- **Refused:** water, streets, houses, bridges, paths, blocks and places that every map needs in the way, and more than half a metre up for each metre along.
- **It is taken back whole or not at all.** If somebody has changed it since, it stays.
- **From above, everything that works on land leaves it alone.** Inside, the brushes shape its floor.

## Rules for land

- **Left alone,** as by the brushes: water, streets that came with the map, places that every map needs, and cells with blocks on them. So land cannot be cut away from below a building.
- **Streets that somebody has drawn** are laid out again on the new land by `Shaping::derive`.
- **The edge is hard,** as he asked for a box.
- **The bottom of a cut keeps the ground that was there.** **[ ]** chooses another, such as stone for a quarry, and **F** takes the one under the cross.
- **Heights are metres above the sea,** not half metres above `Y0` as for blocks, so a pit can go below that.

## Rules for blocks

- **Which surface counts?** A building has floors above each other. The highest one in each cell, so that a tool never reaches into a room.
- **Cells without blocks** stay empty with *Raise*, *Dig*, *Level* and *Smooth*. *Slope* fills them from the ground up, as *Add a box* does, or no ramp could be built on open ground.
- **Material:** that of the top of the column. Where there is none, the one chosen with **[ ]**.
- **As for *Add a box*:** nothing is built into a street, a needed place or somebody who stands there.
- **The brushes work in steps of half a metre.** While the button is held, whatever is less than that waits.
- **On a tunnel,** *Slope* begins at the roof.

## What was tried

- **A slope of blocks looks smooth and is not.** The picture evens it out. On foot, half a metre is too high for a step: somebody who walks against it stays below, and gets up by jumping. For riding, use *Slope* on land or a sloping shape. [SLOPED_BLOCKS.md](SLOPED_BLOCKS.md) has ways to change that.
- **A slanting edge between two paints looks straight.** Paint it in steps, on land, on the tops of blocks or across the seam between them, if that is no higher than 30 cm, and the picture draws the line through them, also at flat angles, as long as no step is longer than 12 m. Steps of 2 x 2 cells or more stay steps. What one hears and rides on still follows the cells.
- **A hard edge of land looks right.** A steep side is drawn as rock.
- Not tried by anybody: the real window, keyboard and mouse.

## In the code

| What | Where |
| --- | --- |
| Tunnels | `Tunnel` in `city/05s_tunnels.inc`; `Shaping::roofed` and `above` |
| Block tools on land | `Earth` in `city/05t_earthworks.inc` |
| Land tools on blocks | `BlockStrokes` in `city/05u_block_strokes.inc`, which makes a `Blocks::Job` of the kind `MOULD` |
| How two paints meet | `BlendKind` and `CellMap::blend` in `city/00b_cell_map.inc`, `Stroke::BLEND`; drawn by `melCurve` and `melBlends`, and `P_BLEND` in the shader |
| The steps | `TUNNEL`, `EARTH` and `MOULD` of `MapStep`, `NET_VERSION` 21; `Stroke::BLEND` 22; edges in `LandPart` and `BlockPart` 23 |
| As text | [MAP_STEPS.md](MAP_STEPS.md) |
| The switch, the outline, the inspector | `MapTool::turned`, `earthy`, `molds` and `bores` in `22e_map_tool.inc`; `Editor::mapKeys`, `event`, `panel` |
| Tests | `harness across`, `harness blend`, and `harness land` by chance |
