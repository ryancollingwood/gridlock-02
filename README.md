# GRIDLOCK '02

New York City, fall 2002. Skate through Hell’s Kitchen, take a cab through Midtown, or cross the bridge into New Jersey. There are twelve jobs to play through and a whole city to explore between them.

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

This is the game from Bijan Bowen’s Claude Opus 5.6 test. The game is one C++ program: [`gridlock.cpp`](gridlock.cpp) includes its parts from [`src`](src). It generates the streets, vehicles, people, sound effects and music at startup.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Choose **Code → Download ZIP**, unzip the folder, then open Terminal in the folder containing `gridlock.cpp` and run

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The game uses macOS frameworks and needs no extra assets or libraries.

## Linux

The game also builds and runs on Linux, with SDL 3 and with free fonts. This is new: so far it has only been tried on a virtual screen, without a graphics chip and without sound. [CONTRIBUTING.md](CONTRIBUTING.md#on-linux) says how to build it.

## Windows

The game also builds and runs on Windows 10 and 11, with SDL 3 and with other fonts than on a Mac. This is new and has been tried on one computer. [CONTRIBUTING.md](CONTRIBUTING.md#on-windows) says how to build it.

## Android

There is a version for phones and tablets with Android 8 or later and OpenGL ES 3.1, with controls on the screen or a gamepad. Playing with others and levels are left out there. It is new, and has been tried in the emulator and on a Pixel 8 Pro. [CONTRIBUTING.md](CONTRIBUTING.md#on-android) says how to build it.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around. On the skateboard: steer finely |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map. There, Q and E or the wheel zoom, ENTER or a click sets a pin, and X clears it |
| Z | Replay the last trick, stunt or crash |
| Y | Write to the others, when you play together. Alone in a level: change between playing and building |
| 0 | In a level: change between playing and building |
| Tab | Show all controls |
| Esc | Pause |

Progress is saved in `~/Library/Application Support/GRIDLOCK 02/save.txt`. The first start paints all signs and posters, and keeps them in `~/Library/Caches/GRIDLOCK 02` (about 10 MB for each city; your own maps share them) so that later starts are faster. You can delete that folder at any time.

## Showing somebody a spot

**F12** takes a snapshot of what you see, everywhere in the game. The picture goes into the folder `snapshots` beside your saved games, and a text is copied to the clipboard: which map and level, where you are, where the camera is and how it is turned, what the middle of the picture shows, and the full path of the picture. Paste it to whoever should have a look. On a Mac you may have to hold **fn** as well.

## With others

Up to eight Macs in the same home network can share one city. One player chooses **Multiplayer** on the title page, or in the pause menu, and opens the city. The others find it on the same page, or type the address shown there. All need the same version of the game.

Everybody brings and keeps their own money, weapons, tapes and stunt jumps. Pickups are shared: what one player takes is gone for the others until it comes back. Races and jobs ask all players: press **T** to join. Press **Y** to write to everybody: **Enter** sends the line, **Esc** closes it. The city closes when the player who opened it quits. Anybody in your network can join an open city, and macOS may ask whether the game may use the network.

## Build your own

**Levels** in the menus puts ramps, ledges, rails, street furniture, pickups, tapes and stunt jumps of your own into New York or Melbourne. Begin one there, then press **Y** in the street to build, and **Y** again to try it out. The tools stand on the left with their keys, 1 to 8: things to build and skate on, props such as street furniture, things to find, jobs, houses, decals, what makes a place alive (steam, light, pigeons, people, parked cars, sounds), and the scene: a time of day that stands still, and streets without traffic or people, only while you build. What you have in hand is on the right with the keys that change it, and **?** shows all keys. Hold **Tab** to see everything a tool has and take it with the mouse. The switch BUILD / PLAY shows which of the two you are doing.

**Shapes** are at the end of the first tool: box, round, dome, spire, gable and vault. One that is put on another jumps to its middle. Click a shape to select it, then press **F** to open it: **Z** and **C** choose a corner, a side or a point of its profile, **K** and **I** pull it, the arrows move a corner, **U** and **O** curve a side or change the width there, **F** adds corners or a step, **X** takes one away, and the right mouse button closes the shape. Below the shapes are materials: take one and click shapes to paint them, **J** and **L** change the colour. While a shape is open its **texture** can be fitted: choose a side, the top, the underside or all sides, then **[** and **]** make the pattern smaller and larger, **,** and **.** turn it (with **Shift** by one degree), the arrows move it, and **SPACE** puts it back. Paint has no pattern, and the grid of glass on a top cannot be moved.

**Shop fronts and doors** of the city can be put on the sides of shapes. They are in the catalogue of the first tool, below the paints: shops, house doors, lobbies, a hotel, a theatre, a garage and more. Point to a flat upright side and click. **J** and **L** choose the name, **,** and **.** the trade, **[** and **]** the shape of a shop front, **G** and **H** its look, **N** and **M** the colour of its stone, **U** and **O** the width, **K** and **I** the height of the ground floor, **Z** and **C** another kind. It jumps to the ends of the side and to its neighbours. The right mouse button empties the hand. Then a click takes a front that is there, **F** makes another one like it, and **X** takes it away. One can look in, but not go in.

**Windows and roofs** for the sides of shapes come next in the catalogue: tenement, brownstone, loft, offices, glass and more. A click gives the side under the cross its rows of windows, **SHIFT** and a click all flat sides. **[** and **]** choose the windows, **,** and **.** the edge of the roof, **G** and **H** the look, **J** and **L** the colour of the wall, **N** and **M** that of its stone, **U** and **O** where the windows begin, **K** and **I** the height of a floor. **F** takes over what a side has, **X** takes it away.

**A whole building in one go:** at the end of the catalogue are fourteen kinds, from a tenement to a fire station. A click dresses the shape under the cross with ground floor, windows and roof; the side that was pointed at becomes the front. **G** and **H** choose which one of its kind. All of it can be changed afterwards.

Hold **Shift** and click several shapes, then press **F**: they become one **object** with a name, which is in the catalogue from then on, in other levels too. Select a copy and press **F** to open it. What you change in it changes in every copy.

A shape or a copy of an object that is finished can be **locked** with **;**, as it lies under the cross, is selected, or is chosen with Shift. Until somebody presses **;** on it again nobody can move, change, paint or remove it, and as long as one copy is locked the shapes of its object stay as they are too. A copy of something locked is free. Decals still stick to it.

**Decals** stick to walls, floors and ceilings: graffiti, posters, stickers, arrows and marks for the ground, cracks, stains, and letters of your own in four styles. **Tab** shows a picture of each. Point to a surface and click. **F** opens a sheet for the text and the colour, **U O** changes the size, **J L** turns it, **[ ]** goes through the colours, **;** gives letters an outline, **G H** wears it out, and **,** **.** makes it fainter or stronger. A decal that you have clicked moves along its surface with the arrows.

Every level has a saved game of its own: money, weapons and tapes from it do not count in the normal game, and the other way round. What you find or earn while you build is not kept. Levels are text files in `levels`, beside `save.txt`, and can be passed on. `./gridlock --level <file>` starts with one, and `--edit <file>` starts building it. [examples/one-of-everything.txt](examples/one-of-everything.txt) shows everything that can be built: `./gridlock --level examples/one-of-everything.txt`. You can open a level to others as well. *Build mode* on the page for playing together says who can build: nobody (DISABLED), only you (HOST ONLY) or EVERYONE. Set it before you open the city, or change it later. With others, **0** changes between playing and building, because **Y** writes to them.

A level can also lie on a **map** of its own: a new one with a few streets on grass, or a copy of Melbourne. The page begins both. There **5** shapes and paints the land (**Space** locks the height for it, **V** unlocks the footways of a copied city), **6** draws roads and footpaths, and **7** adds and takes away blocks and fills whole blocks of the town with houses, while the game goes on; decals, the living things and the scene are **8**, **9** and **-**. With **7** a click puts a block of 1 m on the side of what the cross points to, or on the ground, and with the button held you draw a row or a wall; **X** erases in the same way. **Shift** makes the block half as high, **[ ]** changes the material and **F** takes the one under the cross. A box or something round can be added at once, or cut out of buildings that came with the map. Blocks can get another material in the same ways: one by one, in a box, all that touch, or one material for another on the whole map. Under *Copy and move* a click takes a structure, or what is in a box, into your hand: another click copies it, **F** moves it, **J L** turns it, **V** mirrors it, **G H** lifts it, **U O** repeats it in a row, and **;** keeps it under a name for your other maps. Kept parts are files in `parts`, beside `levels`. Land can be carried in the same way: under **5**, *Copy land* takes the square under the cross into your hand, as large as **U O** and **N M** make it. **J L** turns it, **V** mirrors it, **G H** lifts it, **K I** makes its edge harder or softer, **[ ]** leaves grass and paving as they are, **Space** keeps it in its place, a click puts it down and **;** keeps it for your other maps, in `land`. *Floating blocks* goes with **J L** from one piece that hangs in the air to the next, and **X** takes it away; *Close a hole* fills the hole under the cross with what is round it. **;** turns the tools round: those for blocks then cut, fill and paint the land, and those for land raise, level and slope blocks. *Tunnel*, under **5**, digs a way through a hill with two clicks, and streets can run through it. **X** takes away the building under the cross, also one that came with the map. The trees of the map belong to **2**, the props: a click takes one along to another place, **U O** makes it smaller or larger, **F** copies it and **X** takes it away. *Tree of the map* in the catalogue plants new ones. Ordinary houses belong to **7**, under *One house*: a click chooses the one under the cross, **K I** gives it fewer or more floors, **[ ]** windows or walls of glass, **J L** another colour, **F** the look of the house under the cross, and a second click builds it. Beside a street a click puts a new one down, as wide and deep as **U O** and **N M** make it. With **6** and a road in your hand, **F** takes over the street of the map under the cross: it stays as it is, with its traffic and trams, and from then on the ground follows it like that of a road you have drawn. While you draw a road, **Space** locks a height for the points that follow and **G H** changes it, with **Shift** by whole metres: more than 3 m above the ground it becomes a bridge, and 5 m above another road it passes over it without a junction. **Space** again, and it follows the ground. *Bridge deck* there works in the air: hold the button and lay a deck out from the edge of a bridge, or hold **X** to take it away; **Space** locks another height, and **G H** changes that. Maps are files in `maps`, beside `levels`; whoever gets a level from you needs its map as well, in `maps` or in the same folder as the level. On such a map there are only the jobs, pickups and tapes that the level brings. It can be opened to others like a city: they get the map when they join. More about all of this is in [the plan](docs/LEVEL_EDITOR_PLAN.md).

## Melbourne

**Fly to Melbourne** on the title page swaps New York for the middle of Melbourne: Swanston Street, Flinders Street Station, Federation Square, Princes Bridge and Southbank. Traffic keeps left, and trams run on four lines; Swanston Street and the Bourke Street Mall have no other traffic, but nobody stops you driving there. `./gridlock --city melbourne` goes there directly, and `--city newyork` comes back; the game remembers the last city.

There is skating, driving, traffic, police, taxi shifts, stunt jumps, trick spots and hidden tapes. Instead of the twelve jobs there are eight quests, from a coffee run to a bus full of stranded friends. Their stops, cars and routes are drawn from a seed, so every new game and every repeat leads somewhere else. Melbourne has its own progress, in `melbourne.txt` beside `save.txt`.

The map was converted from the Minecraft world *Mini-Melbourne 2.0 (Education)*. Its streets, landmarks and building sizes come from there; ordinary buildings are rebuilt in the style of the New York map, with made-up shops. That world is the work of its own authors: check its terms before publishing anything made from it.

## Working on the code

Start with [CONTRIBUTING.md](CONTRIBUTING.md). To get the whole game as a single file, run `tools/join.py -o build/gridlock.cpp`. To check or change maps from a script, without the game, see [docs/MAP_STEPS.md](docs/MAP_STEPS.md).

[docs/CONTRIBUTORS.md](docs/CONTRIBUTORS.md) says who contributed what.
