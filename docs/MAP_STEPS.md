# Changing maps from a script

`tools/mapedit.cpp` checks and changes map files (`.map`) without the game, a window or a graphics card. It runs the same code as the editor, so the same steps give the same file. A script in any language writes a list of steps and starts it.

It works on a map of its own: a new one, a copy of Melbourne, or a converted Minecraft world. Melbourne itself needs a copy first. New York has no cells and cannot be changed this way.

## The program

From the project folder, on any system:

```sh
mkdir -p build && clang++ -std=c++17 -O2 -Isrc tools/mapedit.cpp -o build/mapedit
```

| Command | What it does |
| --- | --- |
| `mapedit check MAP` | Reads the map as the game does, and says how large it is or what is wrong |
| `mapedit parts MAP X Y Z OUT.part [NAME]` | Takes the structure at that point out of a map |
| `mapedit land MAP X Z WIDE DEEP OUT.land [NAME]` | Takes a rectangle of land. X and Z are its corner in the north-west |
| `mapedit apply MAP STEPS OUT.map` | Carries out a list of steps |

- **It either does everything or writes nothing.** If a step is refused, it says in which line and why, and ends with 1. A wrong command ends with 2.
- **OUT is overwritten** without a question.
- Files from `parts` and `land` can be put into the folders `parts` and `land` beside `levels`. The editor then shows them under *Kept parts* and *Kept land*. Files that the editor has kept can be used here.
- **The map keeps its number.** People who play together need the same map file. Give the changed file to everybody, and do not mix it with the old one.

## An example

```text
# a hill, a street, and houses beside it
stroke raise -40 4 40 to -20 4 40 wide 40 by 3
road street 0 84 0 170
fill old-town -40 -40 chance 5

# a tower of brick, and a second one with a quarter turn
add brick box 100 100 wide 6 8 from 3 to 9
copy 100.5 5 100.5 at 120 6 120 turn 1

# land that somebody has kept, with a soft edge of 6 m
hold hill.land
lay at 60 7 -100 soft 6

# another hill, and a street through it
stroke level -170 14 0 wide 76 by 1
tunnel -214 4 0 to -126 4 0 wide 24
road street -225 0 -115 0
```

## How a line is written

- One step in a line. Empty lines and lines that begin with `#` say nothing.
- X, Y and Z are metres, as in the game: X to the east, Z to the south, Y above the sea. `F12` in the game copies a text with the place where you are.
- Blocks are 1 x 1 m and half a metre high. A height between two is rounded down.
- `[ ]` can be left out. `...` can be repeated. What is optional has to come after what is not.
- Names of materials, streets and houses are those of the editor in small letters, with `-` for spaces.

| For | Names |
| --- | --- |
| Materials | `brick` `clay` `brown` `tan` `wood` `yellow` `navy` `olive` `sky-blue` `turquoise` `orange` `red` `pink` `white` `cream` `silver` `stone` `slate` `black` `metal` `lamp` `hedge` `bluestone` `sand` `filling` `shop-window` `dark-glass` `blue-glass` `teal-glass` `grey-glass` `bronze-glass` `green-glass` |
| Streets | `lane-one-way` `street` `wide-street` `avenue` |
| Houses | `old-town` `offices` `suburb` `docks` |
| Ground | `grass` `earth` `stone` `paving` `water` |

## Land and water

| Line | What it does |
| --- | --- |
| `stroke BRUSH X Y Z [to X Y Z] wide W ...` | One stroke of a brush, 1 to 80 m wide (under 3 m the square under X Z is always taken). `raise`, `level`, `smooth`, `ramp`, `paint`, `puddle` or `blend` |
| `lay at X Y Z [soft N] [turn N] [mirror] [bare]` | Puts down the land that is held. X and Z are its corner, Y is the height of its edge |
| `tunnel X Y Z to X Y Z wide W [cover K]` | A way through a hill. X Y Z are the ends of its floor, W is 3 to 24 m. It needs 5.4 m of ground above it |
| `cut land SHAPE [cover K]` | The ground in it goes down to the lower height |
| `add land SHAPE [cover K]` | The ground in it comes up to the upper height |
| `tint land K SHAPE` | It gets that kind of ground. This shape has no `from` and `to` |
| `cells by N [cover K] at X Z ...` | Single cells go up by so many metres, or down below 0 |
| `swap land K K` | All ground of the first kind becomes the second, on the whole map |
| `dye land K X Z` | All ground that touches and is of the same kind gets this one |
| `fill-pit X Z [cover K]` | The pit there is filled up to its rim |
| `drain X Z` | Water goes |
| `surface X Z Y` | Water stands at another height |

Behind a stroke, in any order: `by` metres to raise (below 0: to lower), `cover` and a kind of ground for `paint`, `depth` for water, `till` a height that it may reach, `walks` to change footways of a copied city too, `fixed` to keep the height at which it began. `blend` always has `edge` and one of `angular`, `steps`, `curved`, `fade`, `merge` or `edging`: how what lies there meets what lies beside it.

- `and BRUSH ...` in the same line adds another stroke, up to 40. They are one step: `back` takes back all of them.
- `soft` is how many metres at the edge fade into the land that is there, up to 60. `turn` counts quarters, clockwise. `bare` brings the heights alone and leaves grass and paving as they are.

- K is `grass`, `earth`, `stone` or `paving`. Without `cover` the ground stays what it is.
- Heights in these lines are metres above the sea and are not rounded to half metres.

**Land that is laid, cut or filled leaves alone** water, tunnels, cells with blocks on them, streets that came with the map, and places that every map needs. A street that somebody has drawn is laid out again on the new land.

## Streets and houses

| Line | What it does |
| --- | --- |
| `road KIND X Z X Z ...` | A street through these points, up to 60 |
| `high-road KIND X Y Z set\|land ...` | A street with heights of its own: `set` keeps the height, `land` follows the ground |
| `path X Z X Z ...` | A footpath |
| `rub-road N`, `adopt N` | The street with the number N goes, or is taken over from the map |
| `rub-path X Z` | The footpath there goes |
| `fill HOUSES X Z [chance N]` | Houses for the block of streets round that point. Another number gives other houses |
| `clear X Z` | They go |
| `house N X Z wide W D [high H] [glass N] [tint N] [wall COLOUR]` | One ordinary house. N is 0 for a new one, which needs all of these, or the number of a house and one more, with `wide 0 0`. COLOUR is a number |
| `tree N X Z to X Z high H wide R [gone]` | One tree of the map: where it is, and where it goes |
| `deck X Z X Z wide W high Y`, `rub-deck ...` | The deck of a bridge that came with the map |

## Blocks

| Line | What it does |
| --- | --- |
| `add MATERIAL SHAPE` | Blocks where there is air |
| `add MATERIAL half\|whole at X Y Z ...` | Single blocks, up to 64. `half` is half a metre high |
| `rub SHAPE`, `rub half\|whole at X Y Z ...` | Blocks go |
| `tint MATERIAL SHAPE`, `tint MATERIAL half\|whole at X Y Z ...` | They get that material |
| `stroke blocks MATERIAL BRUSH X Y Z ...` | `raise`, `level`, `smooth` or `ramp` on blocks, in steps of half a metre. The material is for places where there is none to go on with |
| `swap MATERIAL MATERIAL` | All of the first become the second, on the whole map |
| `cut SHAPE` | Everything in it goes |
| `take X Y Z` | The structure at that point goes |
| `loose X Y Z` | The piece at that point goes if it hangs in the air |
| `dye MATERIAL X Y Z` | All that touches and has the same material gets this one |
| `copy X Y Z PLACE`, `copy SHAPE PLACE` | A structure, or what is in a shape, a second time |
| `move X Y Z PLACE`, `move SHAPE PLACE` | The same, and it goes where it was |
| `hold FILE` | Takes a file from `parts` or `land` into the hand. Its place counts from that of the list |
| `put PLACE` | Puts down the part that is held |

- **SHAPE** is `box X Z wide W D from Y to Y [yaw A]`, or the same with `round`. X and Z are its middle, A is in radians.
- **PLACE** is `at X Y Z [turn N] [mirror] [pieces] [times N by DX DZ DY]`. X and Z are its corner in the north-west, Y its lowest block. `times` repeats it, each one further by so many metres, for `copy` and `put`. `pieces`, for the same two, leaves out what has no room; without it the whole step is refused.

## Taking back

`back` takes back the last step and `again` does it once more, as **T** and **R** in the editor. It goes back through 60 steps, or less when they have changed very many blocks.

Steps written by `StepLines::text` also have `pull N` or `sum N`. The first joins steps that were one pull of the brush. The second says which part was meant, and the step is refused if it is another one.

## In the code

`StepLines` and `MapScript` are in `src/city/06e_step_lines.inc`. `MapEdit`, which carries out a step, is in `src/city/05q_map_steps.inc`. The scene `land` of the harness runs the same steps in the game and as text, and compares the two map files.

- **This format is to be kept.** What travels between players may change with `NET_VERSION`. A line that worked has to go on working.
- **A new kind of `MapStep`** needs a line in `StepLines::read` and `StepLines::text`, a case in `LandTest::chance`, and a row here.
- **The rules stay in C++.** A second version of them in a script would soon give other maps than the game.
