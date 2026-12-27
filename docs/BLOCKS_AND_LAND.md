# Plan: block tools on land, and land tools on blocks

Every tool of the editor that changes land or blocks, and what it would do to the other one. **Nothing of this is built,** except where it says so. It was worked out by reading the code, not by trying it.

What both share already is in [SHARED_TOOLS_PLAN.md](SHARED_TOOLS_PLAN.md): steps, undo, the network, scripts, and copying and keeping parts. The tools themselves still know only one of the two.

## The switch

- **A block tool works on blocks and a land tool on land,** as now. One key turns that round for the tool in use.
- *Suggested key:* **;**. It is free on maps while nothing is in the hand. With a part in the hand it keeps that part, and then there is nothing to switch.
- **It goes back by itself** when he leaves the block tools or the land tools. Otherwise he comes back later and changes the wrong thing.
- **He has to see it.** The inspector says *Works on: Land*, and the outline has another colour.
- A tool that has no meaning for the other one says so and stays as it is.

## What is different about them

| | Land | Blocks |
| --- | --- | --- |
| How it is stored | One height for each cell of 1 x 1 m | Any number of pieces above each other in each cell |
| Heights | Steps of 1/32 m, from -20 to 200 m | Steps of half a metre, from the lowest level of the map (`Y0`) up to 256 m above it |
| Holes, caves, overhangs | **Impossible** | Yes |
| A wall | A steep slope, 1 m wide: heights are joined from the middle of one cell to that of the next | Upright |
| What it is made of | Grass, earth, paving, stone, water | 31 materials |

**So the rule for land is: a tool sets how high the ground is, and never what is inside it.**

## Block tools on land

| Tool | On blocks | On land | State |
| --- | --- | --- | --- |
| **Cut a box, Cut a round** | All in it goes | The ground in it goes down to the bottom of the box: a pit, a trench, a terrace in a hillside. Refused if ground would be left above the box, because that is a tunnel | New |
| **Add a box, Add a round** | Fills the air in it | The ground in it comes up to the top of the box: a platform, a bank. It always begins at the ground, so nothing floats | New |
| **Single blocks** | Adds or erases one, or a row | One cell goes up or down by a metre, with **Shift** by half | New |
| **Paint blocks, a box, a round** | Another material | Another ground: grass, earth, paving or stone. **[ ]** goes through those four | New; the paint brush does the round one, without an exact edge |
| **Everywhere on the map** | One material becomes another | One kind of ground becomes another. Streets and water stay | New |
| **Paint blocks that touch** (a material) | All that touches, of one material | All ground of one kind that touches | New |
| **Copy a box, Kept parts** | | *Copy land*, *Kept land* | **Built** |
| **Copy a round** | | A round piece of land. The soft edge of *Copy land* does nearly the same | Not needed |
| **Copy a structure** | Finds where it ends by itself | A hill has no end that could be found | No meaning |
| **Move a part** (**F**) | It goes where it was | What would be left there? Copy, then *Level* | Not suggested |
| **Close a hole** | Fills it with what is round it | A pit is filled up to its rim | New |
| **Floating blocks** | Finds them | Land cannot float | No meaning |
| **Houses, One house** | | They are neither blocks nor land | No meaning |

## Land tools on blocks

| Tool | On land | On blocks | State |
| --- | --- | --- | --- |
| **Slope** | A ramp from A to B | Blocks are filled up or cut down to the line. It comes out as stairs of half a metre | New |
| **Level** | Everything to one height | A flat top: what is higher is cut off, what is lower is filled up | New |
| **Raise** | Up, softly | A layer of half a metre at a time on top, in the material that is there | New |
| **Dig** | Down, softly | The same, from the top | New |
| **Smooth** | Evens out | Tops go towards those beside them, in steps of half a metre. Good for rocks out of blocks, bad for roofs | New, last |
| **Grass, Earth, Paving, Stone** | Another ground | *Paint a round* with a material does this. Blocks have no grass or earth | Built, as another tool |
| **Water, Puddle** | | They lie on the ground | No meaning |
| **Copy land, Kept land** | | *Copy a box*, *Kept parts* | **Built** |
| **Roads, Footpath, Bridge deck** | | Roads and decks have heights of their own already | No meaning |

## Rules for land

- **Left alone,** as by the brushes: water, streets that came with the map, places that every map needs, and cells with blocks on them. So land cannot be cut away from below a building.
- **Streets that somebody has drawn** are laid out again on the new land by `Shaping::derive`.
- **The edge is hard,** as he asked for a box. *Suggested:* the soft edge of *Copy land* as a choice, 0 to begin with.
- **The bottom of a cut keeps the ground that was there.** *Suggested:* **[ ]** can choose another, such as stone for a quarry.
- **Heights need another form.** A `Blocks::Region` counts from `Y0` upwards and cannot go below it. On a new map `Y0` is 0 and the land lies at about 4 m, so a pit could be only 4 m deep. Land can go down to -20 m.

## Rules for blocks

- **Which surface counts?** A building has floors above each other. *Suggested:* the highest one in each cell, so that a tool never reaches into a room.
- **Cells without blocks** stay empty with *Raise*, *Dig*, *Level* and *Smooth*. *Slope* fills them from the ground up, as *Add a box* does, or no ramp could be built on open ground.
- **Material:** that of the top of the column. Where there is none, the one chosen with **[ ]**.
- **As for *Add a box*:** nothing is built into a street, a needed place or somebody who stands there.
- **The brushes work in steps of a few centimetres, blocks in half metres.** The host has to count, not each computer for itself, or one pull rounds differently from the next. *Suggested:* a dab says to which height, not by how much.

## In the code

| What | Where |
| --- | --- |
| Cut, fill and paint land in a region | A new function beside `Shaping::stroke` in `city/05d_shaping.inc`, with the same cells left alone |
| Slope, Level, Raise, Dig on blocks | A job for `Blocks::plan` in `city/05e_structures.inc`: a list of ranges to fill and to clear, which it can do already |
| The steps | `CUT`, `ADD`, `TINT`, `SWAP` and `DYE` say that they mean land; a `Stroke` says that it means blocks. Limits in `pass`, and `NET_VERSION` goes up |
| Undo | `MapEdit::Past` keeps cells and columns already |
| Scripts | `cut land box ...` and `stroke slope blocks ...` in [MAP_STEPS.md](MAP_STEPS.md). Lines without the word mean what they mean now |
| The switch, the outline, the inspector | `MapTool` and `Editor::mapKeys`, `event`, `panel`, `keys` |

## Order

| Step | What | Size | Why then |
| --- | --- | --- | --- |
| **1** | The switch; *Cut* and *Add*, box and round, on land | Medium | What is missed most, and it settles the key and the look |
| **2** | *Slope* and *Level* on blocks | Medium | One line or height, easy to show before the click |
| **3** | *Paint* a box or a round, *Everywhere*, and all that touches, on land | Small | Only the ground changes, no heights |
| **4** | *Raise* and *Dig* on blocks, *Single blocks* on land | Medium | Brushes that are held down need the rounding above |
| **5** | *Close a hole* on land, *Smooth* on blocks | Small | Only if somebody misses them |

**Done when,** for each step: with the switch off everything is as before; undo gives back every cell; two computers have the same map; a list of the same steps as text gives the same file.

## To be tried first

- **Do stairs of half a metre look and ride like a ramp?** The picture smooths stepped edges (`MelRound`), but wheels and feet may still feel them. If not, a ramp out of blocks is for looking at, and a sloping shape is for riding.
- **Does a hard edge of land look right?** It is 1 m wide, however high it is, and the ground's texture may be stretched on it.
