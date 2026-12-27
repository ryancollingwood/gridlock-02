# Plan: touching up a map from Minecraft

A map that came out of Minecraft has holes, leftovers and simplified parts. The editor can take blocks away today: **X** removes a building, **7** cuts a box or a round piece out of it and gives blocks another material. It could not add a block. This plan closes that gap and the others that a touch-up runs into.

**Built so far: all steps, 0 to 7.**

Decided on 2026-12-27: the block brush comes first. Where this page says *suggested*, whoever builds it may choose otherwise and says so here.

## What is missing

| | Today | Step |
| --- | --- | --- |
| Adding blocks | **Built:** single blocks, a box, something round | 1 |
| Painting | **Built:** single blocks, an area, everywhere. Before, only all touching blocks of one material | 2 |
| Copying and moving parts of a building | **Built:** a structure, a box or something round; also in a row, and kept for other maps | 3 |
| Finding leftovers and closing holes | **Built:** from one floating piece to the next; a hole is closed with a click | 4 |
| Trees that came with the map | **Built.** Before, only a road that was drawn through them removed them | 5 |
| Ordinary houses | **Built:** changed, and put down one by one. Before, they could only be taken away | 6 |
| Streets that came with the map | **Built:** can be taken over. Before, they could only be taken away and drawn again | 7 |
| Decks of bridges that came with the map | **Built:** a brush for them | 7 |
| Stairs, slopes, signs and doors | Simplified or lost by the converter | Not planned: shapes and decals do this |

This was read out of the code, not tried on a freshly converted world. Step 0 does that.

## What there is to build on

- **Blocks are columns.** `CellMap::stand` and `thin` hold runs for each cell of 1 x 1 m: from a up to b in half metres above `Y0`, of one material (`MM_...`). Runs of a cell are in order and do not overlap. At most 512 half metres high.
- **`Blocks`** (`city/05e_structures.inc`) has a box or round `Region`, cuts it out, and paints a `Patch`.
- **`MapStep`** (`city/05q_map_steps.inc`) is one change. The host puts all steps in order and everybody runs the same ones, so the same step must give the same map everywhere. `Past` keeps the columns of a rectangle before and after, which is all that undo needs.
- **Saving needs nothing new.** Columns, trees and houses are in the map file already.
- **The picture** is built from the columns (`05_world/46a_melbourne.inc`). A change builds the tiles within 44 cells again, because of the coarser picture.

## Rules for every step

- The editor keeps showing before a click what will happen: an outline, its size, and why something cannot be done.
- **T** takes back one whole action, **R** does it again. One pull of the brush is one action.
- What a guest sends has limits in `pass`, and `MapRoom::apply` refuses the rest. Raise `NET_VERSION` once for each step that changes messages.
- Nothing may be built into a street, into a place that every map needs (home, hospital, police station, paint shop), or outside the map. Whoever stands where a block comes must not be stuck in it.
- On a map without any of this, nothing changes: world and sound stay the same in `tests/compare.sh`.

## Steps

One commit or more for each, in this order. 5, 6 and 7 do not need 3 and 4.

| Step | What | Size | Needs |
| --- | --- | --- | --- |
| **0** | Look at what a converted map really needs | Small | |
| **1** | Block brush: add and erase | Large | |
| **2** | Paint a block, an area, or one material everywhere | Medium | 1 |
| **3** | Copy, move, turn, repeat and keep a part | Large | 1 |
| **4** | Find leftovers, close holes | Medium | 1 |
| **5** | Trees that came with the map. **Built** | Medium | |
| **6** | Ordinary houses: change one, put one down. **Built** | Large | |
| **7** | Streets and bridges that came with the map. **Built** | Large | |

### 0. What a converted map needs

Go through a copy of Melbourne, which came out of the same converter, and list with places and pictures: holes, floating blocks, walls that end in the air, wrong materials. Put the five most common ones here. They are what steps 1 to 4 are tried on.

**Done** on 2026-12-27, by a search through the cells and by looking at some of what it found. The numbers are what the search found, not what is wrong: much of it is meant to be so.

| What | Found | For example at (x, y, z) | Helps |
| --- | --- | --- | --- |
| Single blocks of another material than all round them. Bands and balconies end in the middle of a front | 353 | -391, 146, 598; -388, 130, 565; -20, 15, 378 | Painting, 2 |
| Bare ground without a cover, as pale patches in lawns and pavements | 265 cells | 23, 7, 178; -379, 1, 671; -496, 0, 552 | A brush for the land; erasing closes them beside what it takes |
| Parts that touch nothing. 105 of them are brown; those looked at are bits of lamp posts that came apart. Others are sunshades | 137 | -294, 6, 423; 93, 12, 754; 114, 17, 345 | Erasing, 1; finding them, 4 |
| Undersides in the air with a wall on one side only | 136 | -121, 6, 509; -40, 17, -399 | Adding, 1. Most of those looked at are roofs and ledges |
| Openings of up to 2 m in a wall | 774 | 39, 39, 157; 73, 15, 137; 206, 35, -31 | Adding, 1; closing them, 4. Nearly all have others like them beside them, as windows do. Only 33 stand alone in a wall of one material |

The filling of the walls (`MM_CORE`) is seen nowhere. No whole wall is missing in Melbourne: a map that was converted less carefully will have worse faults, and none was at hand.

### 1. Block brush

A tool **Blocks** in the place **7**, which is now called Fill and holds houses for a block, cuts and materials. *Suggested:* the catalogue gets the headings Add, Take away, Paint, and Houses for a block.

- **One block** at a time, on the side of the block that the cross points to, or on the ground. Holding the button and moving goes on in the same plane, so that a wall can be drawn.
- **A box or a round piece,** with the size keys that the cut has: **U O** both, **K I** height, **N M** width, **G H** how high it begins, **J L** turns it.
- **Material:** **[ ]** goes through them. **F** takes the one under the cross.
- **Erasing** with **X** held: the same brush, the other way round. The cut that exists stays.
- What is there already stays as it is: adding fills only air. The inspector says how many blocks will be added.
- A block is 1 x 1 m and half a metre high. *Suggested:* one press adds a cube of 1 m, SHIFT half of it.
- **Thin things** such as railings are a kind of their own (`thin`). They can be erased; adding them is not part of this step.
- **Limits:** a box as large as the cut allows; a number of runs for the map, measured first, so that a map stays playable and its file can still be read.

**Done when** `harness blocks` shows: adding and erasing the same box gives the columns back exactly; runs stay in order, without overlap, with neighbours of one material joined; a player can stand on what was added; undo, redo, saving and opening keep it; two computers have the same map after the same steps; rubbish from the network is refused.

**Built.** The place **7** is called Blocks, with the headings Add, Take away, Paint all blocks that touch, and Houses for a block. What is different from the above, or was open:

- **X** with the box or the round piece erases what is in it, thin things too. It is a step of its own (`RUB`), because it is taken back cell by cell and leaves the streets alone. The cut is as it was.
- **Streets:** blocks may not come nearer than 6 m above a road or tracks, 3 m above a footway, or into the deck of a bridge and that much above it. Higher up they may, for a bridge between two houses or an awning. The needed places are free for 8 m each way and 6 m up. A box leaves out such cells and says so; it is refused only if nothing is left.
- **Whoever is there:** the host refuses blocks where a player stands. Cars and people get on top. Trees and objects of the level stay where they are, also inside the new blocks.
- **Taking back** is done for each cell, so that it still works when others have changed the map elsewhere since. A cell that somebody else has changed in the meantime stays as they left it.
- Neighbours in a column are joined only where a new block touches them. Adding and erasing then gives the same runs again, also where a converted map has two of one material on top of each other.
- Erasing the last block over bare ground paves that cell, as taking a building away does.
- The cross follows the blocks of the map and not the picture, where walls are smoother.
- **Limit:** 1,000,000 runs for a map; Melbourne has 277,000. The largest map there can be, 2048 x 2048 cells, was filled with runs by chance: with 1,000,000 its file has 4.2 MB (8 are allowed) and 19 MB unpacked (32 are allowed), and is read in 0.2 s. With 3,000,000 it nearly reaches the first limit. How a map with that many looks and plays was not tried.

How long a step takes on a copy of Melbourne, on the main thread (`MapRoom::worst`), and until the picture shows it. Measured in the scene `blocks` on one Mac, with other programs running:

| | Step | Taking it back | In the picture after |
| --- | --- | --- | --- |
| One block | 1.5 ms | 1.7 ms | 0.11 s |
| A pull of the brush, 6 blocks each time | 1.5 ms | 1.7 ms | 0.11 s |
| The largest box, 80 x 80 m and as high as a map can be | 2.8 ms | 2.3 ms | 0.57 s |

### 2. Painting

- **One block,** and a **box or round piece** as in step 1.
- **All that touch,** as today.
- **Everywhere on the map,** one material for another. It asks first and says how many blocks that is.
- *Not now:* one face of a block. A run has one material for all its sides, so this would need a new map file.

**Done when** each of the four can be taken back as one action, and only what was outlined has changed.

**Built.** The catalogue has the heading Paint with Paint blocks, Paint a box, Paint a round and Everywhere on the map; all that touch keeps its own heading, with a ware for each material. What is different or was open:

- The keys are those of step 1: **[ ]** and **F** for the material, **Shift** for half a metre, and a pull paints a stripe in the plane where it began. **X** does nothing with these tools, so that nobody erases by mistake.
- **Everywhere:** the first click takes the material under the cross and says how many blocks have it, the second does it. The right button or another tool leaves it.
- A box leaves the filling of the walls as it is, and so does Everywhere. Single blocks of it can be painted where a cut has laid it open.
- What lies outside the playable area is not changed.
- It is two more steps, `TINT` and `SWAP`. `NET_VERSION` stays 17, as step 1 was not published before.

Measured like step 1: the largest box takes 2.6 ms to be painted. The most common material of Melbourne, 1,121,000 blocks of half a metre, takes 21 ms everywhere, 11 ms to take back, and 1.7 MB of memory for that. How long it takes until the whole city shows it was not measured.

### 3. Copy and move

- Choose a part with a box or with the structure under the cross. It becomes an outline in the hand that follows the cross.
- Turn by quarters, mirror, and step up and down by half metres. Other angles would tear blocks apart.
- **Move, copy,** and **repeat** in a row: so many times, so far apart.
- **Keep** a part under a name, in a folder beside `objects`, for other maps too. Such files can come from anybody: the same strict reading as for maps.
- A step names where it comes from and where it goes, not the blocks. Only a kept part has to be sent, in pieces and with a limit.

**Done when** a part that is turned four times is as before, a move is taken back as one action, and a repeat gives the same on two computers.

**Built.** The catalogue has the heading Copy and move with Copy a structure, Copy a box, Copy a round and Kept parts. A click takes the part into the hand, where it stays until the right button puts it away. In the hand:

| Key | |
| --- | --- |
| **Click** | Copies it here. **F** moves it here |
| **J L** or the wheel, **V** | A quarter turn; mirrored along x, however it is turned |
| **G H** | Half a metre lower or higher, with **Shift** two metres |
| **U O**, **N M**, **K I** | How many in a row, up to 20; to the east, south, west, north, or on top of each other; how far apart |
| **Space** | Holds it in its place while he looks at it from all sides |
| **[ ]** | All or nothing, which is how it begins; or only what fits |
| **;** | Keeps it under a name. **, .** go through the kept ones |

What was open, or is different:

- **It has to fit as a whole.** Something in the way, a street, a needed place or the edge of the map, and nothing is done; the outline is red and the inspector says why. It is orange where the part can be moved but not copied, because only itself is in the way. Only copies can be put down in pieces, by choice. A move is always whole and always one, so no block is lost.
- **Taking back a move** is whole as well. If somebody has built where the part came from, or changed it where it is, it stays where it is and says so. All other steps still go back cell by cell.
- **What he saw is what he gets:** the step carries a sum of the part (22 bits). If somebody has changed it since, a move is refused. A copy is then sent from his hand, like a kept part: otherwise a copy beside the original, which grows together with it, could be made only once.
- **On a slope** it stands as deep in the ground as before, measured in its middle. On top of blocks it stands on them.
- **Limits:** 200 cells each way and 40,000 runs. The largest of 120 structures of Melbourne taken by chance has 33,000. Ordinary houses cannot be taken: they are not made of blocks.
- **Files** are in `parts`, beside `objects`: a line with a checksum, the name, and the packed runs, at most 256 KB; at most 200 files. There is only one way to write a part, and whatever is not written that way is refused as a whole. Damaged files are left out and counted. The editor cannot delete one: that is done in the folder.
- **Over the network** a kept part travels in pieces of 24 KB (`GIVE`) and is put down by its sum (`PUT`). Everybody keeps the last part of each seat. When somebody joins, all of them are forgotten and the editor sends its part again. `NET_VERSION` stays 17.

Measured in the scene `parts`, on one Mac with other programs running, with a structure of 184 x 178 m and 18,500 runs: 0.9 ms to take it into the hand, 0.6 ms for a quarter turn, 20 ms to see whether five of them on top of each other fit (only when the outline has moved to another cell), 26 ms to build them, 3 ms to take them back. Packed it has 9 KB.

**Land** can be copied and kept in the same way since then, with nearly the same keys: see [SHARED_TOOLS_PLAN.md](SHARED_TOOLS_PLAN.md#what-was-built).

### 4. Leftovers and holes

- **Show floating blocks:** all that hangs together and touches neither ground nor deck, with its size. Go from one to the next, **X** takes it away.
- **Close a hole:** point into it. It is filled with the material round it, if it has walls on all sides and is not too large.
- Both only suggest. Nothing goes without a click, because a sign or a crane may be meant to hang.

**Done when** holes and floating blocks that a test makes are found, and what stands on the ground is not.

**Built.** The catalogue has the heading Repair with Floating blocks and Close a hole.

- **Floating blocks:** the nearest one comes first. **J L** or the wheel go to the next, and the camera flies to where it can be seen; a click chooses the one under the cross; **X** takes away the one with the green outline. The others nearby have a faint one. The inspector has its number, size, material and height above the ground.
- Blocks hold each other also where only edges or corners meet. What touches an ordinary house or leads out of the playable area counts as held, and so does everything with more than 20,000 runs. Trees, props and objects of the level hold nothing, so something that hangs on one of them is shown as well.
- Taking one away is a step of its own (`LOOSE`), which names a point in it. Everybody follows its blocks again, and refuses it if they reach the ground by then.
- **Close a hole:** the first closed opening along the look is outlined, block for block, before the click. Closed means blocks or ground on all sides in one plane, upright or level; if it is closed in several, the smallest is taken. At most 48 half metres in a layer, which is 24 blocks of 1 m. The layers behind it are filled too, up to four, as long as they do not open into a room.
- It gets the material that most of its rim has. The filling of the walls does not count, and where nothing else is round it the hole is not offered. Closing it is an `ADD` like any other, so streets stay free.
- Windows are holes for this tool too: it cannot know what is meant to be open.

In Melbourne it finds 136 floating pieces, one fewer than step 0 did, in 34 ms, once for every change of the map while the tool is in use. All of them can be taken away. In walls of the city 150 holes of half a metre were made by chance, with four different seeds: all of them are found, and 140 to 144 are closed exactly as they were. The others get the more common material of their rim, or are closed in another plane.

### 5. Trees

With the tool Props the trees of the map can be pointed to, like things of the city: **click** to move, **G H** and **U O** for height and crown, **F** for a copy, **X** to remove. They are a list in the map (`CellMap::tree`) and have no numbers. *Suggested:* a step names a tree by its place, to a tenth of a metre, as it is kept in the file.

**Done when** a tree can be moved, changed, copied and removed, all of it can be taken back, and drawing a road still fells those in its way.

**Built**, in the scene `trees`. What is different from the above, or was open:

- **One size, not two.** The map has a height and a crown for each tree, but the picture only uses the larger of the two (`CellMap::Tree::size`). So there is one pair of keys, **U O**, 1 to 40 m, and height and crown keep their proportion. Two would have changed how every tree of Melbourne looks.
- **New ones** come from a copy or from *Tree of the map* at the end of the catalogue. The trunk under the cross counts like any prop; the crown only if nothing else is there.
- **A step names a tree by its place in the list and by where it stood.** Both have to be right, or somebody has changed it meanwhile.
- **The list never moves up.** Which leaves a tree has depends on its place in it, so before, a road that felled one tree changed all that came after it. Now a tree that goes leaves a hole, in the file a tree without a size, and new ones come to the end.
- **Taking back** is done for one tree and works whatever others have done since, unless they changed that tree or something was built there. The other way round, taking back a road leaves trees alone that somebody has moved since.
- A tree cannot go where a street, tracks, water, a deck, blocks, a house or another tree is, nor within 2 m of a place that every map needs. On a footway it can. Some trees of Melbourne stand where they could not be put today; those can still be taken back to there.
- The step is `TREE`. `NET_VERSION` stays 17.

A step takes 0.9 ms on average on a copy of Melbourne with its 930 trees, and 1.3 ms at most in about 390 steps; 22 ms at most while other programs were busy. On one Mac.

### 6. Ordinary houses

- **Change one** under the cross: height, colour, share and style of glass.
- **Put one down:** a rectangle beside a street, turned towards it. Filling a block does the same for many, so it shares its rules (`Shaping`).
- What a house is used for depends on its place and number on such a map. *Suggested:* leave that for later.

**Done when** a changed house looks the same after opening the map again, has a door on a footway, and undo gives the old one back.

**Built**, in the scene `homes`, as *One house* in the catalogue of the blocks. What is different from the above, or was open:

- **One tool for both.** With a house under the cross a click chooses it, and the next one builds it as it is shown. Beside a street a click puts a new one down.
- **Floors, not metres,** because the picture rounds to whole floors. A click of the key goes on until there is one more or one less.
- **No share of glass.** The picture only knows walls with windows and walls of glass (more than 24 percent), so the keys go through windows and the six kinds of glass. High walls are of glass by themselves as soon as a part of them is.
- **A colour is exact.** Until now the picture took a colour like the one in the map, by chance. One that somebody has chosen has a mark (`MapHouse::PAINTED`, one bit more in the file) and stays as it is. Older versions of the game cannot read a map with such a house.
- **Parts change together.** A converted map has cut buildings into parts; all of them get as many metres more or less, and the same look. Whoever stands on the roof stays on it.
- **A new one** goes to the nearest street within 45 m, 5 to 60 m wide and 6 to 60 m deep. If it does not fit it moves back from the street, up to 8 m. It has to have a footway before its door, and it does not go on trees, blocks, decks, other houses, places that every map needs, or a player.
- **Taking back:** a change works for that house alone, whatever others have done since. A new house goes back like a filled block: only while nobody has changed roads or houses since. Its look counts for itself there, too.
- What a house is used for is left for later, as suggested. It can change with the number of floors or the kind of wall, because the picture decides it from those.
- The step is `HOUSE`. `NET_VERSION` stays 17.

A change takes 1.2 ms on average on a copy of Melbourne, a new house 24 ms, because the walks and lanes are laid out again after it, and taking back up to 26 ms, on one Mac.

### 7. Streets and bridges

- **Take over a street:** one that came with the map becomes one that was drawn here, with the same line and width. After that the ground follows it, and all that exists for drawn streets works.
- **Decks:** cells of a bridge can be added, removed, and set to a locked height with the brush.
- Trams and the traffic of the old street need care: its number changes, or it has to be kept.

This is the least certain step: try taking over one street of a copy of Melbourne before building the rest.

**Done when** traffic drives over a street that was taken over as before, and nothing falls through a changed deck.

**Built**, in the scene `streets`. The trial went well: on a copy of Melbourne all 54 streets can be taken over, with and without trams and over the river, and lanes, junctions, signals and tracks come out exactly the same. What was found, and what is different from the above:

- **The number stays,** and the name, the line, the junctions and the tracks with it. So traffic and trams need nothing new. **F** with a road in the hand takes over the street under the cross.
- **What had to change for it:** a street drawn here laid its footway across city streets that it met, and gave signals to its junctions by its own rule. Now it leaves streets of the city alone, signals are only worked out again where a road comes or goes, a street with trams has the cover of tracks, and a street that runs over a bridge which is there uses its deck.
- **What it is good for:** land below it can be raised and dug without changing the street, and the ground beside it follows. The street itself keeps its line and height: a new one has to be drawn for that.
- The kerb is straight afterwards, so along some streets a strip of 1 m changes between road and footway, and the bank at the end of a bridge can be shaped anew. A footway that was wider than a drawn one keeps the rest, also when the street is taken away later.
- **Decks** are a brush of their own, *Bridge deck* beside the roads, 1 to 12 m to each side. It works in the plane of its height, not on the ground far below. Without a locked height it goes on at that of the deck where it begins. New cells get the cover of the deck beside them.
- A deck stays as it is where a street or a path runs over it, and a new one needs 4.5 m of room above a street. It does not go through blocks, houses, the ground, or a player; pillars below it may stay. Whoever stands on it goes up and down with it, and comes to the ground if it is taken away.
- **Taking back** a street works like that of a road, and only while nobody has changed roads or houses since. A deck goes back cell by cell, all of one pull at once, and spares what others have changed.
- Found on the way, and left as it is: between the last cell of a deck and its bank there is a gap of half a metre in the ground that the game asks for, on Princes Bridge also in the built-in Melbourne. Traffic goes over it as before.
- The steps are `ADOPT` and `DECK`. `NET_VERSION` stays 17.

Taking over a street takes 26 ms on average on a copy of Melbourne, 32 at most, on one Mac; the streets around the player fill with traffic anew, as after every change of the roads. A step of the brush for decks takes 3.3 ms, 3.8 at most.

## Checks

- Each step has a scene in `tests/`, in `tests/run.sh`, and in the table of scenes.
- `tests/run.sh` and `tests/run.sh asan` after each step. The network tests end both.
- Pictures with `LOOK=<folder>` of the tool, its catalogue and its inspector, looked at by whoever builds it.
- **Only a person can say** whether it feels right with mouse and keyboard, and whether a real map gets better with it.

## Risks

| Risk | Answer |
| --- | --- |
| A click takes too long, because so many tiles are built again | Measure it in step 1 with a block and with the largest box. A brush collects its blocks and sends them ten times a second, as the one for land does |
| Undo needs too much memory | It keeps only the columns of the rectangle. Measure "everywhere on the map" |
| The outline of a structure grows, because added blocks join two buildings | Say so in the inspector. Cutting separates them again |
| Somebody is walled in | Refuse blocks where a player stands; move others up as when land is raised |
| Another branch changes messages at the same time | `editor/footway-switch` uses `NET_VERSION` 15, this branch 17 since step 1. Whoever joins them takes a higher number |
