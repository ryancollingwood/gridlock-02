# Plan: sharing the tools for land and blocks

The editor can shape land and build with blocks, but only inside the running game and only on a map of one's own. This page says what of that can be used elsewhere already, what is in the way, and in which order to change it.

**Built: all four steps,** on 2026-12-27. What came out differently is below. The rest of the page is the plan as it was before, so "now" and "today" in it mean the time before that.

What comes next, block tools on land and land tools on blocks, is in [BLOCKS_AND_LAND.md](BLOCKS_AND_LAND.md).

## What was built

| Step | Where |
| --- | --- |
| 1. Steps and undo in `city` | `MapStep` and `MapEdit` in `city/05q_map_steps.inc`. `MapRoom` is a `MapEdit` that also looks after the game |
| 2. A tool for scripts | `tools/mapedit.cpp`; `StepLines` and `MapScript` in `city/06e_step_lines.inc`; the format in [MAP_STEPS.md](MAP_STEPS.md). `KeptFile` in `city/05p_kept_files.inc` reads and writes the files of parts |
| 3. Parts made of land | `LandPart` in `city/05r_land_parts.inc`, the step `LAY`, `NET_VERSION` 20. In the editor *Copy land* and *Kept land* under **5**: `LandHand` and `LandFiles` in `22q_land_parts.inc`, files in `land` |
| 4. One copy of each | `Blocks::without`, `KeptFolder` in `22k_block_parts.inc`, and `Shaping::needed` with a distance |

- **Heights of a land part are counted from its edge,** from the mean along it, not from its middle. Counted from the middle, a hill put on flat ground would be a flat top in a ditch.
- **The edge fades** over as many metres as somebody chooses, 0 to 60, and 8 to begin with.
- **Water is left out on both sides.** Water in the part leaves the ground there as it is, and water on the map stays.
- **`MapEdit` asks and `MapRoom` answers:** `inTheWay` is virtual and says no by itself. `change` and `back` report in a `MapEdit::Done` what the game then has to do: tiles, puddles, people, and a `DROP` for the others.
- **A step is one line of text,** also when it has many strokes: otherwise taking it back would take back only the last of them. The test found that.
- **`mapedit` also has `land`,** which takes a rectangle of land out of a map.
- **Land and building together** is still two files.
- **The converter does not call `mapedit check` by itself.** It would need a compiler. Do it by hand after `convert.py`.

**Not checked:** how it feels in the real window with keyboard and mouse, and Melbourne on one kind of computer against another. All tests ran on Linux without a window, with a harness for Linux that is not on this branch. `tests/compare.sh` needs a Mac.

## The answer

- **The tools themselves are shareable today.** All that changes land and blocks is in the layer `city`. A program that includes `city.h` and nothing else can run it: no window, no graphics, no game.
- **The list of steps is not.** `MapStep`, which describes one change, and the code that carries it out are in `21b_map_room.inc`, among the menus and the game loop. Most of that file does not need to be there.
- **Blocks can be carried from map to map, land cannot.** A building can be copied, kept as a file and put down on another map. A hill can not: nothing like `BlockPart` exists for land.

So: move the steps down into `city`, build a command-line tool on them, and add a part made of land.

## How it is layered now

| Layer of the tool | Land | Blocks | File | Needs the game |
| --- | --- | --- | --- | --- |
| What a map is | `CellMap` | `CellMap::stand`, `thin` | `city/00b_cell_map.inc` | No |
| One change | `Shaping::stroke`, `Pond` | `Blocks`, `Structure`, `BlockPart` | `city/05d` to `05n` | No |
| A change as data, for the network and for undo | `MapStep`, `MapRoom::Past` | the same | `21b_map_room.inc` | **No, but it is there** |
| What the game does about it | `MapRoom::apply` | the same | `21b_map_room.inc` | Yes: tiles, cars, people, players |
| The tool in the hand | `MapTool` | `MapTool`, `PartHand` | `22e`, `22k` | Yes: cross, keys, outlines |
| Kept for other maps | **Nothing** | `PartFiles`, folder `parts` | `22k_block_parts.inc` | Only for the folder |

## Who can use them

| Where | Land and blocks | Why |
| --- | --- | --- |
| A map of one's own, a copy of Melbourne, a converted Minecraft world | Yes | All are a `CellMap` in a map file |
| Another map | Blocks by **Kept parts**. Land no | See step 3 |
| Another person | Blocks: they build together, or one passes on a file from `parts`. Land: only the whole map | A part file is read as strictly as a map, so it may come from anybody |
| Melbourne itself | By way of a copy | A level has no place for changed cells; it only names its map |
| New York | No | It is made by rules and has no cells. It would have to be converted first. Shapes, objects and decals of a level work there |
| A script or another program | Not yet | See steps 1 and 2 |

## Steps

One commit or more for each. 3 and 4 do not need 2.

| Step | What | Size | Kind | Needs |
| --- | --- | --- | --- | --- |
| **1** | Steps and undo move into `city` | Medium | Moving | |
| **2** | `tools/mapedit.cpp`: check and change map files from a script | Medium | New | 1 |
| **3** | Parts made of land | Large | Behaviour | 1 |
| **4** | One copy of what is written two or three times | Small | Restructuring | |

### 1. Steps and undo move into `city`

A new file `city/05q_map_steps.inc`, after `05h_water.inc`, gets what never asks the game:

- `MapStep`, whole.
- Of `MapRoom`: `Past`, `Given`, `give`, `source`, `partly`, `reach`, `place`, `columns`, `cut`, `pools`, `run`, `merge`, `restore` and `room`, in a struct that holds one map and the lists `done` and `undone`. *Suggested name:* `MapEdit`.

`MapRoom` keeps what is about the game: waiting for the workers, `Stands`, `lift`, `free`, `roofs`, `inTheWay`, `relay`, and passing steps on.

- **`apply` and `back` have to be cut in two.** Between checking a step and doing it they ask whether somebody stands there, and afterwards they lift people. `MapEdit` needs one question that the caller may answer ("may these ranges be filled?") and has to report what it changed. `Shaping::changed` does the second already.
- **`back` also tells the others** when a step cannot be taken back (`DROP`). It should return that, and `MapRoom` sends it.
- `pass(IO &, MapStep &)` stays in `22a_session`: `city` may not know the network. Nothing that is sent changes, so `NET_VERSION` stays.

**Done when** `tests/headers.sh` and `tests/layers.py` pass, `tests/compare.sh` says `same` everywhere, and `tests/run.sh asan` passes.

### 2. A tool for scripts

`tools/mapedit.cpp` includes `city.h` and is built with one command, as `tools/fonts.cpp` is. *Suggested:*

| Command | What it does |
| --- | --- |
| `check MAP` | Reads the map as the game does and says what is wrong |
| `parts MAP X Y Z OUT.part` | Takes the structure at that point out of a map |
| `apply MAP STEPS OUT.map` | Carries out a list of steps, one in a line |

- **`check` helps at once.** `tools/minecraft/mapfile.py` repeats the limits of the game by hand, and says itself that only the game finds roads which are too short or turn back. The converter could call `check` at the end.
- **Python stays the language for scripts, C++ the only one that knows the rules.** A script writes steps and starts the tool. A second version of `Shaping` in Python would soon give other maps than the game.
- **Steps need a text form.** Today they exist only as bytes between players, which change with `NET_VERSION` and are no format to keep files in. *Suggested:* a line for each, with words as in a level file, and with the limits that `pass` has.
- `PartFiles::write` and `read` have to move into `city` too, without the folder.

**Done when** the same steps give the same file here and in the game, and rubbish is refused.

### 3. Parts made of land

`LandPart`: a rectangle of heights, counted from its middle, with the cover of each cell. It is taken from `CellMap::base` and `under`, the land without its roads, and `Shaping::derive` works out the roads on it again. So a hill can be put below a street.

What it leaves out, as the brush does: cells with blocks on them, streets that came with the map, and places that every map needs. Streets and ground nobody has seen become paving.

Open, and to be tried before it is built:

- **The edge.** Put down as it is, it ends in a step. *Suggested:* it fades into the land over the outer cells, with the soft edge that `Stroke` has.
- **Water.** Its surface is in `CellMap::pool` and must stay level. *Suggested:* leave water out at first.
- **Land and building together.** `BlockPart::foot` is one number for the whole part: how deep it stood in the ground. On a slope that is not enough. A part that has both would carry a whole place. *Suggested:* two files of one name first, and one kind of file only if that is a nuisance.
- **Turning** works as for blocks, by quarters.

It needs new steps for sending it and putting it down (`GIVE` can carry the bytes), so `NET_VERSION` goes up.

**Done when** land that is turned four times is as before, undo gives back every cell, a street across it still works, and two computers have the same map.

### 4. Written more than once

| What | Where | Do |
| --- | --- | --- |
| Cutting a piece out of a column | `Blocks::cut`, `Blocks::plan` (erasing), `BlockPart::plan` (moving) | One function |
| Reading a folder of kept things, names of files, the limit of 200 | `PartFiles`, `ObjectFiles` | One template; each keeps its own format. Step 3 would be the third |
| The list of places that every map needs | `Shaping::needed` (8 m), `Trees::no` (2 m) | One function that is given the distance |

**Leave alone:** the searches for what hangs together, in `Structure::follow`, `Blocks::patch`, `LooseBlocks::follow` and `Pond::at`. They look alike, but each has another rule for what touches: corners, material, height, how far a fence leads. One function for all would be harder to read than four.

## Not suggested

- **A library that other programs link to.** The parts of `city` are `static` and made for one compilation: see [NEXT_STEPS.md](NEXT_STEPS.md#6-give-each-layer-a-header-done). A program of its own avoids that.
- **One tool for shapes and blocks.** Shapes are things of a level, with slopes and any angle. Blocks are cells of a map. They share how they are chosen and drawn in the editor, and that is enough.
- **Changed cells inside a level,** so that Melbourne could be shaped without a copy. It would be a second way to keep a map, with undo and network of its own.

## What was tried

Two programs of about 40 lines each, compiled on Linux with `clang++ -std=c++17 -Isrc` and `city.h` alone. They are not in the project. `MapStep` and the functions of `MapRoom` were copied out of `21b_map_room.inc` by line number, unchanged.

| Tried | Result |
| --- | --- |
| A structure of Melbourne (48 x 19 cells, 3,211 blocks) taken as a `BlockPart`, packed and unpacked | The same; 252 bytes |
| Raising and levelling land on an empty map, that part turned and put on it, a box added, erased, and taken back with `Blocks::back` | All done, without the game |
| The same twice | The same map file, byte for byte |
| `MapStep`, `reach` and `run` as they are: a stroke, a road, houses for a block | Compile in `city` and work |
| `Past`, `columns`, `cut`, `pools`, `source`, `room`, `merge`, `restore` | Compile in `city`. They were not run |
| A first `LandPart`: 60 x 60 cells of Melbourne with 20.5 m between lowest and highest, put on an empty map | All 3,600 cells arrive with their heights, and `MapFile` reads the map again |

**Not tried:** the cut through `apply` and `back`, anything in the running game, the look of land that was put down, land across a street or beside water, and Melbourne on one computer against another.
