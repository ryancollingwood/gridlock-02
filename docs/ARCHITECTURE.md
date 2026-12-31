# GRIDLOCK '02: how the code fits together

Notes for finding your way around the source: about 74,500 lines in `src/`, included in order by `gridlock.cpp`. File names below are relative to `src/`.
See [CONTRIBUTING.md](../CONTRIBUTING.md) for building and testing, [FINDINGS.md](FINDINGS.md) for review results and [NEXT_STEPS.md](NEXT_STEPS.md) for planned work.

## The short version

- One C++17 program compiled as a single unit, macOS only, no assets and no third-party libraries. Everything is generated at startup.
- It renders with OpenGL 4.1 core, plays sound through Core Audio, and draws text with Core Text and Core Graphics. Window and sound sit behind `src/platform.h`. Cocoa is called through the Objective-C runtime, so there is no Objective-C source.
- The world advances in fixed 1/120 s ticks. Drawing blends the last two ticks.
- Subsystems are global singletons that refer to each other directly.
- It was published as one file and split here without changing the code. `tools/join.py` puts it back together.

## Section map

| # | Section | File | Parts | Main types and globals |
| --- | --- | --- | --- | --- |
| | **Core** | [`core.h`](../src/core.h) | 4 | `vec3`, `quat`, `mat4`, `Rng`, `Input`, `gTime`, `Env gEnv`, `EventBus gEvents` |
| | **City** | [`city.h`](../src/city.h) | 13 | `RoadMap gMap`, terrain, `Solid`, `Prop`, `CityPlan`, `ParkPlan`, `Tile`, `World W`, `Level gLevel`, `Workshop workshop` |
| | **Snapshot** | [`snapshot.h`](../src/snapshot.h) | 8 | `Skel`, `VehS`, `Snap`, `Hero`, `Dash`, `Viewer`, `Seat *gSeat`, `Past gPast`, `Recorder recd` |
| | **Net** | [`net.h`](../src/net.h) | 4 | `Writer`, `Reader`, `Udp`, `Tcp`, `Teller`, `Listener` |
| 2 | Renderer | [`02_render.inc`](../src/02_render.inc) | 15 | `Mesh`, `MB` (mesh builder), GLSL sources, `Renderer R` |
| 3 | Signage and text | [`03_text.inc`](../src/03_text.inc) |  | `Paint`, `Atlas gAtlas`, `UI ui` |
| 4a | Printing for vehicles | [`04a_vehicle_printing.inc`](../src/04a_vehicle_printing.inc) |  | `CarSigns`, `LawSigns`: plates, liveries, badges, dials |
| 5 | The world | [`05_world.inc`](../src/05_world.inc) | 53 | `Kit` (builds geometry), `TileArt`, `PropArt`, loading of tiles, `drawCity` |
| 6 | Characters | [`06_people.inc`](../src/06_people.inc) | 9 | `Look`, `solveBody`, skinning, poses, clips |
| 7 | Vehicles | [`07_vehicles.inc`](../src/07_vehicles.inc) | 16 | `VehSpec`, `Vehicle`, `Garage cars`, `CarShapes`, `CarArt` |
| 7a | Effects | [`07a_effects.inc`](../src/07a_effects.inc) |  | `Fx fx`: sparks, smoke, fire, tyre marks |
| 7b | Motorcycles and BMX | [`07b_bikes.inc`](../src/07b_bikes.inc) | 4 | `BikeGeo`, `BikeRig`, `BikeArt` |
| 7c | Vehicles as obstacles | [`07c_vehicle_collision.inc`](../src/07c_vehicle_collision.inc) |  | what to bump into, stand on and shoot at |
| 7d | Bodies | [`07d_bodies.inc`](../src/07d_bodies.inc) | 2 | `Ragdoll`, `npcSkel` |
| 7e | Trams | [`07e_trams.inc`](../src/07e_trams.inc) |  | `Trams trams`, Melbourne only; its functions are in 16 |
| 8 | Audio | [`08_audio.inc`](../src/08_audio.inc) | 14 | `Foley`, `Noises`, `Band`, `Radio`, `Mixer`, `Audio snd`, `Ears ears` |
| 9 | Driving and crashing | [`09_crash.inc`](../src/09_crash.inc) | 12 | `Shell`, `Contacts`, `Crash crash`, `BikeSim` |
| 10 | Computer drivers | [`10_drivers.inc`](../src/10_drivers.inc) |  | `Streets streets`, `Pilot` |
| 11 | Street life | [`11_street_life.inc`](../src/11_street_life.inc) | 16 | `WalkNet`, `Life life` |
| 11a | Traffic, declared | [`11a_traffic_state.inc`](../src/11a_traffic_state.inc) |  | `Traffic traffic`; its functions are in 16 |
| 11b | Flat tyres | [`11b_flat_tyres.inc`](../src/11b_flat_tyres.inc) |  | `FlatTyres flats`, for every vehicle |
| 12 | Police and armed people | [`12_police.inc`](../src/12_police.inc) |  | `Actor`, `Squad`, `Police police`; its functions are in 14a |
| 13 | Skating | [`13_skating.inc`](../src/13_skating.inc) |  | `Skater`, one for each seat, `DT` |
| 14 | The player | [`14_player.inc`](../src/14_player.inc) | 9 | `Player`, one for each seat |
| 14a | What the police do | [`14a_police_actions.inc`](../src/14a_police_actions.inc) | 8 | `Police` functions |
| 14b | Skater pose | [`14b_skater_pose.inc`](../src/14b_skater_pose.inc) |  | `Skater::animate` |
| 14c | Parked lots | [`14c_parked_lots.inc`](../src/14c_parked_lots.inc) |  | `Lots` |
| 14d | Punctures | [`14d_puncture.inc`](../src/14d_puncture.inc) |  | `FlatTyres::puncture` |
| 14e | Beats | [`14e_beats.inc`](../src/14e_beats.inc) |  | `Beat`, `Moment`: what was worth seeing again |
| 14f | Parked cars of a level | [`14f_placed_cars.inc`](../src/14f_placed_cars.inc) |  | `PlacedCars placedCars` |
| 15 | Replay and camera | [`15_replay.inc`](../src/15_replay.inc) | 5 | `Replay replay`, `ChaseCam cam`, `ModeCam mcam` |
| 15a | Stunts | [`15a_stunts.inc`](../src/15a_stunts.inc) | 3 | `Garage::people`, bike tricks, `Moments` |
| 15b | Letting go | [`15b_letting_go.inc`](../src/15b_letting_go.inc) |  | skaters and bikes leave a rail or ramp that a level takes away |
| 16 | Traffic | [`16_traffic.inc`](../src/16_traffic.inc) | 10 | `Traffic` and `Trams` functions |
| 17 | Things to find | [`17_places.inc`](../src/17_places.inc) |  | `Places places`, pickups, stunt jumps |
| 18 | Missions | [`18_missions.inc`](../src/18_missions.inc) | 19 | `DEF` (the job table), `Job` (one job while it is done), `Missions missions` (the city's jobs: those that run, and those on offer) |
| 18a | Drawing | [`18a_drawing.inc`](../src/18a_drawing.inc) | 12 | `drawPlayer`, `drawCrowd` and so on, `EffectsArt fxArt`, `GunArt`, `PlacesArt`, `Harbor` |
| 19 | Ink | [`19_ink.inc`](../src/19_ink.inc) |  | `Ink ink`, flat drawing for the HUD and menus |
| 19a | Rolling and hitting | [`19a_rolling.inc`](../src/19a_rolling.inc) |  | `Roll`: a part of the picture in which something longer is rolled. `Spots`: what the mouse can hit. For the menus and the catalogue of the editor |
| 20 | HUD | [`20_hud.inc`](../src/20_hud.inc) |  | `Hud hud` |
| 20a | Chat | [`20a_chat.inc`](../src/20a_chat.inc) |  | `Chat chat`: the line being typed and the last few messages. They travel through 22a |
| 21 | City plan | [`21_chart.inc`](../src/21_chart.inc) |  | `Chart chart`, radar and full map |
| 22 | Saved progress | [`22_saves.inc`](../src/22_saves.inc) |  | `SaveData`, `Saves saves` |
| 22a | Playing with others | [`22a_session.inc`](../src/22a_session.inc) | 5 | `Host host`, `Guest guest`, `Building building`, `Finder finder`, `sitDown`: see [MULTIPLAYER.md](MULTIPLAYER.md) |
| 22b | Level files and maps | [`22b_levels.inc`](../src/22b_levels.inc) |  | `LevelFiles levelFiles` |
| 22c | Jobs in the editor | [`22c_job_sheet.inc`](../src/22c_job_sheet.inc) |  | `JobMarks`, `JobSheet`: moving and rewriting the jobs of the city, and writing new ones |
| 23 | Front end | [`23_front.inc`](../src/23_front.inc) |  | `Tally`, `Front front` |
| 22d | Changing a building | [`22d_house_tool.inc`](../src/22d_house_tool.inc) |  | `HouseTool`: what the keys of the editor make of a building of the city |
| 22f | Panels of the editor | [`22f_editor_panels.inc`](../src/22f_editor_panels.inc) |  | `EditorPanels`: draws the rail, the inspector, the strip of keys, the sizes at the thing and the catalogue. What they show is a `Panel`, which `Editor::panel` works out. `Tray` is the catalogue: what can be clicked while TAB is held |
| 22g | Scene while building | [`22g_scene.inc`](../src/22g_scene.inc) |  | `Setting`: the time of day, the sky and what is left out in the picture of the editor. `Game::draw` puts it on for one picture and takes it off again: the game never sees it |
| 22p | Shop fronts on shapes | [`22p_front_tool.inc`](../src/22p_front_tool.inc) |  | `FrontTool`: a front in somebody's hand, where it lands and what the keys make of it; `WallTool`: windows, roofs and whole buildings |
| 22h | Shapes in the editor | [`22h_shape_tool.inc`](../src/22h_shape_tool.inc) |  | `ShapeTool`, `ShapeLines` (a shape that is open: corners, sides, profile), `Brush`, and `ObjectFiles`: the objects that are kept in `objects/`, beside the levels |
| 22i | What makes a place alive | [`22i_ambient_tool.inc`](../src/22i_ambient_tool.inc) |  | `AmbientTool`: what the keys of the editor do to effects, animals, people, cars and sounds of a level, and their marks |
| 22j | Decals in the editor | [`22j_decal_tool.inc`](../src/22j_decal_tool.inc) |  | `DecalTool`: what exactly the cross points to, how a decal follows its surface, its keys, and the warning when it hangs over an edge |
| 22k | Parts out of blocks in the editor | [`22k_block_parts.inc`](../src/22k_block_parts.inc) |  | `PartHand`: a part of a building that follows the cross, `PartFiles`: those that are kept in `parts/`, beside the levels, and `LooseList`: the way from one floating piece to the next |
| 22q | Land in the hand | [`22q_land_parts.inc`](../src/22q_land_parts.inc) |  | `LandHand`: a piece of land that follows the cross, and `LandFiles`: those that are kept in `land/`, beside the levels |
| 23a | Editor | [`23a_editor.inc`](../src/23a_editor.inc) |  | `Editor editor`: building a level. It changes nothing itself: it asks `building`, which decides at once or asks the host |
| 23b | Touch | [`23b_touch.inc`](../src/23b_touch.inc) |  | `Touch touch`: a stick and buttons on the glass, which press the keys of a keyboard, and say how far to lean on the board. Included by 24 |
| 23c | A postcard | [`23c_postcard.inc`](../src/23c_postcard.inc) |  | `Postcard`: F12. A picture as PNG, and a text for the clipboard that says where it was taken |
| 24 | Game loop and window | [`24_game.inc`](../src/24_game.inc) |  | `Game game`, `Pacer`, `Window window`, `main` |

The first three are **layers with a header**. Everything numbered may use all of them. The rest keep the numbers of the original file; 1 and 4 went into the layers, and so did some parts, so a few numbers are missing.

Sections with parts are folders; the section file lists each part and what is in it. Nearly a third of the code is `Kit` (`05_world/02` to `47`), the geometry and sign painting for the city.

## The three headers

Read these first: the comment at the top of each lists what the layer offers.

| Header | May use | Answers |
| --- | --- | --- |
| `core.h` | The C++ library | What is a vector, what time is it, what just happened? |
| `city.h` | `core.h` | Where is the road, what stands here, can I see that far, is this tile loaded? |
| `snapshot.h` | `core.h` | Where is everybody now, and where were they up to 30 seconds ago? |
| `net.h` | `core.h`, `snapshot.h` | How does another computer hear of it? |

Each compiles alone, without the renderer, OpenGL or any other Apple library. `tests/headers.sh` checks that.

- **The city's plan is not its geometry.** `CityPlan` and `ParkPlan` say what stands where, and need nothing loaded. `Kit` inherits from `CityPlan` and builds from it, so the two cannot disagree. Traffic, crowds and the map on the screen ask the plan directly.
- **`World` is declared in `city.h`, but tiles are built in section 5.** `init`, `stream`, `prepare`, `commit` and `drop` are defined in `05_world/48_world_streaming.inc`, and so is `CityPlan::dealShop`, in part 47, because it picks from the painted shop signs. How a tile looks is in `TileArt`, which the header only names.
- **`fx` and `snd` have no header.** They are one-way outboxes too, but both do work of their own: particles ask the loaded city about the ground, and sounds use the sound card.

## Startup

In `24_game.inc`; `Desk` and `Speaker` are in `src/platform/`, once for Cocoa and once for SDL 3. `main` → `Window::run`:

1. `Desk::open` creates the window and GL context.
2. `Saves::open` reads the save file and applies the options.
3. `Game::init` compiles shaders, paints the atlas, builds distant geometry for all 539 tiles, loads the tiles around home, and starts the sound-synthesis threads.
4. `Game::warm` draws one of everything so the driver finishes its shaders behind the loading screen.
5. `Audio::start` starts the radio thread and opens the output device through `Speaker`.

## One frame

`Window::picture` → `Game::frame` → `advance`, `mix`, `draw`.

- **`advance`** handles menu keys, then either steps the replay or runs 0 to 8 ticks. Frame time is capped at 50 ms, so below 20 fps the game slows down rather than skipping.
- **`tick`** runs in this order: player, skater, traffic, parked lots, police, vehicle physics, pedestrians, missions, cleanup (`nobodys`, `sane`). It then writes a `Snap`, records it, and steps effects.
- **`mix`** passes what the camera can hear to the audio thread.
- **`draw`** queues meshes and lights, renders, then paints the HUD or menu.

### Rules to keep when changing things

- **Draw random values in a fixed order.** When arguments or overloaded vector operators use the same `Rng`, draw into local variables first, from left to right.
  Windows can evaluate them in the reverse order. Keep each arithmetic expression intact so its rounding stays the same.

- **`Snap` (`snapshot/03_world_snapshot.inc`) is the boundary between simulation and drawing.** Live view and replay both draw from it. Anything that moves and must appear in replays belongs there. `Recorder` static-asserts the order of its arrays.
- **`gSeat->hero` is read by everybody and changed only by its owners.** Money, health and weapons change through functions of `Hero`, the wanted level through `Police`, place and direction through `Player`. `tests/ownership.py` checks this.
- **Events last one tick.** Push with `gEvents.push`; read `gEvents.last`, never `now`. The queue drops events past 256 per tick.
- **Vehicle slots are reused.** Keep the index together with `gen` and check both. `VEH_MAX` is 72 and `Garage::spawn` returns -1 when full.
- **Indices into `W.sol`, `W.rails` and `W.props` are valid only while their tile is loaded.**
- **`Input::hit` is true for one tick**, and is cleared inside the tick loop.
- **`Desk` reports, `Window` decides.** `src/platform/` turns what the system says into a `DeskEvent` or a call of `DeskOwner`; what it means for the game is in `24_game.inc`, once for all systems.
- **A file uses only its own layer and those below it:** `core`, `city` and `snapshot`, then the rules, then everything seen and heard, then menus and the game loop. `tests/layers.py` checks this; `tests/layers.py --list` shows the layer of every file.
- **A prototype knows no city.** What is built once round the origin and drawn in many places stands on y = 0: `Kit::apart` keeps `Kit::ground` from asking for the land, which is 8.9 m high at the origin of Melbourne. The scene `props` checks it.
- **Gameplay does not draw.** Everything that moves is drawn in `18a_drawing/`, from the `Snap` and from what the simulation holds. Drawing may read the simulation but must not change it. Only the files that model cars and bikes, in `07_vehicles/` and `07b_bikes/`, may build meshes before that. `tests/ownership.py` checks this from the gameplay side.
- **Gameplay does not touch the recorder, the replay or the cameras.** It reads the last tick from `gPast`, and reads the viewpoint and asks for camera turns through `gSeat->viewer`. `tests/ownership.py` checks this too.
- **In a shader, no derivatives inside a branch that depends on the pixel,** nor after an early `return` or `discard` that does: no `dFdx` or `fwidth`, and no `texture()` of a picture that has smaller copies. They are undefined there. On Apple silicon a few pixels then differ from run to run, and edges get dashes. `main()` of the scene shader takes the derivatives of `vP` and `vUV` first; read with `tx` or `ns` of a `mat3x2` (`P3`, `U3`), which brings them along, or with `textureLod`. A material does not call `bump` but sets `bh` and `bk`. Use a derivative outside of every branch as well, or the compiler moves it into the one that needs it.
- **Read the height of the land through `CellMap::land` or `landAt`,** not from `y`: the first cell under the deck of a bridge counts as level with the road before it (`shore`), so that the road does not dip into a slot there.
- **`gTime` rewinds during replay** and is restored by `endReplay`.
- **`Game::sane` hides NaNs** by removing the affected car or person, or by moving the player back. When debugging physics, put a breakpoint there.

## Decals

What a level sticks to walls, floors and ceilings (`ED_DECAL`) is no board in front of a wall. `Kit::stick` cuts the triangles that a tile has already with the box of the decal, and what is left of them, 3 mm further out, is its mesh. So it follows steps and slopes, and where nothing is below it nothing is seen.

- **One draw call for a tile.** All its decals are one mesh of the material `M_DECAL`, in the order of their numbers: the later one lies on top. They are blended after everything solid and before the sky and the glass, take light and shade like any wall, and cast no shadow. Larger ones, from 4 m², are also cut out of the distant look of the tile.
- **Painted pictures are kept on disk** (`47a_picture_cache.inc`). The function given to `Atlas::add` runs only when the file does not fit, so it may paint and nothing else: work out sizes, texts and tables outside of it. A picture with the name of the city in it is marked `named` (`Kit::Sheet::add`) and painted at every start, because maps with other names share the file. If a picture is to depend on something else about the city, add that to `PictureCache::print`.
- **Pictures and letters are in `gAtlas`.** They are painted after everything else, so that nothing else changes its place there. The catalogue of the editor shows them from there too (`Ink::print`), as the player had each of them last.
- **A decal belongs to every tile that it may touch** (`sticks`), and each cuts its own part.
- **What it sticks to:** everything that a tile builds, and props that nobody can knock over; not water, leaves, wire fences, glass panes and lamps, and nothing that moves.
- **When what is below changes or goes,** the decal stays in the level and is cut out of what is there now. If that is nothing, nobody sees it; it comes back with its surface. The editor counts it among the changes that are in vain and shows its outline to whoever has the tool for decals. On a map that is being shaped it goes up and down with the ground.
- **Limits:** 600 in a level, 120 in a square of 64 m, 6000 triangles each, 28 letters, 0.1 to 24 m.
- **The editor needs the exact surfaces,** which are given away once a tile is on the graphics chip. `Walls` (`05_world/48a_surfaces.inc`) lets a worker build the tiles near the cross once more, aside, as long as somebody has the tool for decals.

## Coordinates

Metres; x is east, z is south, y is up. 47th Street is z = 0. Manhattan covers 34th to 60th Street and 12th to 1st Avenue; New Jersey is at negative x.

In Melbourne the origin is the crossing of Swanston and Collins Streets, and the Yarra lies at about y = -2.2. The land is not flat there: ask `W.ground` or `CellMap::floor` for a height instead of assuming 0.

## The second city

`gCity` is `NEW_YORK` or `MELBOURNE`, chosen by `Saves::city` from `--city` or `city.txt`. `OWN_MAP` is for a map from a file: see [LEVEL_EDITOR_PLAN.md](LEVEL_EDITOR_PLAN.md), steps 11 to 16.

What is true of one city only is in its `CityDef` (`city/00_city_def.inc`): the side of the road, how it looks, its name and texts, and tables of its places. `cityDef()` is that of the city that is loaded. Ask it, or `keepLeft()` and `cellLand()`, and not for the name of the city; only the jobs and quests do that. The two cities of the program are in `city/01a_cities.inc`.

There are two kinds of land:

- **New York follows rules** that are code: `RoadMap::build`, `terrainY`, `blockAt`, and most of `05_world`. No other city can use them.
- **Everything else is a `CellMap`** (`city/00b_cell_map.inc`): a grid of one-metre cells with nodes, roads, houses and places. It owns all it holds. Each node, road and house has a number that is never given to another. `cellMap()` is the one that is loaded.

`MapFile` (`city/05c_map_file.inc`) writes a `CellMap` to a file and reads it; the format is described there. `useMap` takes one into use. It has to be called on the main thread before the city is built, because everybody reads the cells without a lock. While the game runs only `MapRoom` (`21b_map_room.inc`) changes them. It is a `MapEdit` (`city/05q_map_steps.inc`), which carries out a step and takes it back and knows nothing of the game; `tools/mapedit.cpp` uses the same: see [MAP_STEPS.md](MAP_STEPS.md). `MapRoom` waits until no thread is building a tile, applies one `MapStep`, and has everything laid out again that depends on it (`relay` in traffic, trams, people, signals and the chart). Whatever keeps the number of a lane, a walk or a parked car has to be part of that. What stands on the cells changes with `TAKE`, `CUT` and `DYE`; then the columns before and after are kept for taking it back, and more tiles are built again, because walls are rounded by what stands near them. The block brush (`ADD`, `RUB`, and `TINT` and `SWAP` for painting) keeps only the cells that it has changed (`Blocks::Kept`), and joins the steps of one pull into one. It never touches a street, so nothing is laid out again for it but walks and parking spots. `COPY`, `MOVE` and `PUT` work the same way with a `BlockPart` (`city/05k_block_parts.inc`): a step says where the part comes from, by a region or a point, a sum of its blocks, and where it goes. If the sum is another one, somebody has changed the part since, and the step is refused. The blocks themselves travel only for a part from a file: in `GIVE` steps, which everybody keeps for that seat (`MapRoom::given`) until a `PUT` names their sum. `FORGET` drops them, because whoever joins has not heard them; the editor then sends them again. `LOOSE` takes away what hangs in the air at a point; everybody follows its blocks again and refuses it if they reach the ground. Closing a hole needs no step of its own: `BlockHole` only works out which spots an `ADD` has to fill.

`MapFiles` (`22b_levels.inc`) keeps them in the folder `maps`, and a level names the one it lies on by its number: `LevelFiles::begin` loads both when the program starts. `Level::city` and `gCity` are then `OWN_MAP`. `cityWork()` says how many jobs the city itself has, which is none there, so do not take everything that is not Melbourne for New York. `Front::here()` is the city of the program to go back to.

What differs:

| What | Where |
| --- | --- |
| Land, deck, buildings and trees, as compressed data | `city/00_melbourne_data.inc`, **generated**: do not edit it |
| Reading that data into a `CellMap` | `city/00c_melbourne.inc` |
| Places, districts, names on the map, footpaths, tram lines | `city/01a_cities.inc` |
| Lanes and junctions from the roads | `RoadMap::lay` |
| Ground, landmarks, rails and street furniture of a tile, shape of a tram | `05_world/46a_melbourne.inc` |
| Trams: tracks, stops and junctions | `city/08_tram_lines.inc` |
| Trams: running them, drawing them | `16_traffic/09_trams.inc`, `18a_drawing/12_trams.inc` |
| Ordinary buildings: styles, shop names, verandahs | `05_world/46b_melbourne_houses.inc` |
| The backs of those buildings along the lanes: doors, pipes, hoists | `05_world/46c_melbourne_lanes.inc` |
| The towers of Melbourne: podiums, fins, panels, sunshades, frames, balconies | `05_world/46d_melbourne_towers.inc` |
| Verandahs with iron lace and towers on street corners | `05_world/46e_melbourne_ironwork.inc` |
| Keeping left | `keepLeft()`; `Streets::hand()`: +1 on the right, -1 on the left |
| Pavements and paths | `WalkNet::buildMelbourne` |
| Pickups, tapes, jumps, trick spots | tables of type `Both`, one list for each city |
| Map and radar | `Chart::buildMelbourne` |
| Quests: people and texts | `18_missions/03a_melbourne_quests.inc` |
| Quests: what the seed decides, stages | `18_missions/08a_melbourne_scripts.inc` |

The model reaches the screen in two ways:

- **Ordinary buildings are rebuilt.** `tools/minecraft/rules/buildings.py` finds them in the model and takes them out of it. For each one it writes an outline, a height, a colour, a share of glass, and what each wall looks at (`MEL_HOUSE`, `MEL_CORNER`). `melLot` turns that into a `Lot`, and `raise` builds it as it builds New York. Between Elizabeth and Russell Streets the outlines are rectangles; at Southbank they are convex, with up to eight corners.
- **Landmarks keep the shape of the model, smoothed.** `MelRound` follows the outline of the cells and moves the corners of stepped edges onto the slope they stand for, so domes, arches and spires come out round. To keep a building as a landmark, add it to `landmarks` in `tools/melbourne/city.toml`.
- **Steps between two covers or materials are drawn as one line.** `melBorder` (`05_world/45a_melbourne_steps.inc`) finds them on land, on the deck and on the tops of blocks up to 8 m above the land, with the same rule that rounds walls (`MelSteps`). Nothing in the map changes: feet and wheels still feel the cover of the cell, which is half a metre off at most. Checkerboards, tiles and straight edges stay sharp, and so does a border where three covers meet. Where the land, a deck and the tops of blocks meet with a lip of at most 30 cm (`MEL_LIP`), `melCorner` moves the corner for all of them at once. Whatever is drawn there has to ask it, or it gapes. It follows what one sees first, so that a path goes on straight from the land onto a tunnel, and the seam itself only where both sides look alike. A higher lip is a step or a wall, which is up to `MelRound`. Cut cells are marked `FITTED`, so that `cook` keeps their points in place at every distance. A change of a cover builds the tiles within `MEL_BORDER` cells again.
- **`CellMap::blend` says for each cell how its edges look** (`BlendKind`). `melBorder` asks `melBlend` for it: corners go to the line, round it, or stay. For *Fade*, *Merge* and *Edging* the cells below stay whole, and `melBlends` lays what is beside a cell over it once more. Such points have their share in `Vtx::c[3]`, at most `BLENT`, and what kind it is in the emissive. `cook` puts them into the family `FM_BLEND`, which is drawn after everything solid and before the decals, with all ground and wall materials in one shader. The two sides of an edge add up to one, so nothing shows where they meet. `LandPart` and `BlockPart` carry it along, and have it in their bytes only if a cell is not angular, so that all others keep their bytes and their sums.

The lamps, wires, signs and trams of the model are removed. The game puts up its own.

To make the data again from the world file (Python with numpy, scipy and Pillow):

```sh
python3 -I tools/minecraft/world.py WORLD.mcworld WORKDIR
python3 -I tools/minecraft/convert.py tools/melbourne/city.toml WORKDIR src/city/00_melbourne_data.inc
```

| What | Where |
| --- | --- |
| What is true of this world only: bounds, levels, paving, roads, bridges, landmarks | `tools/melbourne/city.toml` |
| What each kind of block is, for every world | `tools/minecraft/blocks.toml` |
| The rules, one class for each, and their order (`RULES`) | `tools/minecraft/rules/` |
| What the rules read and change | `City` in `tools/minecraft/city.py` |
| Reading and checking the TOML files | `tools/minecraft/config.py` |
| Writing the data | `tools/minecraft/pack.py`, `tools/minecraft/mapfile.py` |

To convert another world, write another `city.toml`. Each of its tables but `[map]` belongs to the rule of that name. The fields of the rule's class are the settings, and those with a default may be left out. So a threshold can be changed for one city, as with `leaves = 0.4` under `[find_trees]`. A setting that is unknown, missing or of the wrong kind stops the converter with a message that names it.

To add a rule, write a dataclass that derives from `Rule`, with a `table` and an `apply(city)`, and put it into `RULES` after the rules whose results it needs.

- `world.py` reads the older Bedrock format only, in which a colour is a property of a block (`concrete`, `color=red`). Newer Bedrock worlds and Java worlds need work there.
- One block counts as one metre.
- The land has two layers at most: the ground, and a deck over it. `Bridges` finds those of the bridges and tunnels named in `city.toml`. `Underpasses` finds the other ways below the street by itself, if one can walk into them. On a map of one's own a road drawn over a pond can lie lower than that: `World::lowDeck` says where there is no room, and a player on foot or in the water stops there as at a wall. Cars, passers-by and the police do not heed it. Further floors below the street stay as blocks, and rooms at street level are filled in. The log says what was lost: see [MINECRAFT_LAYERS.md](MINECRAFT_LAYERS.md). A tunnel that somebody digs is made of the same two layers: its floor is the land, and its roof is a deck of grass, earth or stone. `CellMap::roofAt` knows it by that, so do not give such a cover to a bridge. `Hills` of the converter makes such roofs, too.
- Roads are not found: their courses have to be traced by hand in `city.toml`.
- `pack.py` writes C++ for Melbourne only. For any other city `mapfile.py` writes a map file, when the last argument of `convert.py` ends in `.map` or is a folder. `[map.places]` in the settings says where home, hospitals, police and paint shops are; what is missing is made up. The number of the map comes from its name and source, so levels on it find a city that was converted again.

### Quests

Melbourne has eight quests instead of the twelve jobs. The table `CITY_QUESTS` says who gives each one and where; `QUESTS` is the same with the changes of a level. `Job::questStep` runs its stages, with the same tools as the jobs.

`Missions::questPlan(q, round)` decides where a quest leads: stops, passengers, parked cars, race gates, target scores and time limits. It draws everything from three numbers: the seed of the saved game, the quest, and how often it has been done. It changes nothing and reads no clock, so the same numbers always give the same plan. A second try is therefore the same quest again, and the next round is a new one. Only places that a car can reach by road are used, and a bus never has to turn back in the road.

The seed is `quest_seed` in `melbourne.txt`. It is 3000 for the first game, and **New game** draws another one. `quests` in the same file counts how often each quest has been done.

To add a quest, extend `QuestId`, `CITY_QUESTS` and `JobKeys` (its name in level files), then add a case to `questPlan` and to `questStep`. `tests/harness jobs 5 200 melbourne` plays every quest twice and checks the plans of twelve seeds.

### Trams

Ten trams run on four lines, all the time and wherever the player is. `tramLines()` traces the tracks from the roads marked `tram` in `melRoads()`. A line has two runs, one for each direction. A tram has a cab at both ends: at the end of the line it changes direction and crosses over to the other track.

`Trams::step` looks at the signals, the stops, the other trams, and everything in `Traffic::ob`. A tram rings its bell and brakes for people and vehicles. An empty car left on the track is pushed away slowly after 14 seconds.

- The body is a solid of the `World` that moves (`World::shift`), so whatever stops at a wall stops at a tram. `Trams::velocity` tells the crash code how fast that wall moves.
- `Trams::strike` handles whoever is run over, and wakes the cars that a tram touches.
- Streets with trams have one lane for cars beside the tracks, so they carry half the usual cars and few drivers turn into them: `Traffic::tramStreet`, used by `density` and `pick`.
- Swanston Street and the Bourke Street Mall have no traffic and no parked cars: `Traffic::carFree`. `Traffic::survey` marks their lanes `shut`, and with them the lane of Bourke Street that leads only there. The player, racers and police may drive there.
- `Traffic::closeLanes` (`16_traffic/11_closed_lanes.inc`) closes lanes that a level blocks, on top of those the city closes itself (`cityShut`). It hands the result to `RoadMap::shut`, a new object after each change. `RoadMap::route` also runs on the thread for the radar: ask `closures()` there, not `shut`.
- Drivers see trams as `Ob` with `who` from `Traffic::TRAM` on, and what a level has placed from `Traffic::FIXED` on. Ask `isTram(who)`, `isWalker(who)` and so on, instead of comparing numbers. `Trams::comes` tells them to give way before the tracks, and `Trams::near` does so for people on foot.
- `Trams::power` is off during the quest LAST TRAM HOME. The trams then stop clear of the junctions, without lights.

The harness checks in Melbourne that trams keep apart, stop at red, do not jump and get on. Nobody boards them: people do not get on or off, and the player can only ride on the roof.

### What is missing

The twelve jobs, New York's street races, Murray's Motors and the harbour.

## Streaming

`World::stream` (`05_world/48_world_streaming.inc`) runs every frame. Tiles go `EMPTY → QUEUED → BUILT → LIVE`.

- Within 150 m a tile is built in full by a worker thread (`prepare`); beyond 230 m it is dropped.
- Only the main thread calls `commit` (GL upload, collision grid) and `drop`.
- Normally one tile is committed per frame, plus any within 12 m. With `block = true`, or if the tile under the player is missing, the main thread waits.
- `hold` stops tiles being dropped during a replay.
- What a level adds is in tiles of its own, `TK_EDIT`, over those of the city. What it hides is left out when the city's tile is built. After a change the new tile is built aside (`Tile::next`) and exchanged in one step, and `letGo` in `15b_letting_go.inc` takes players off what goes.
- A shape is an outline and a profile (`Shape`, `city/05f_shapes.inc`). `ShapeBody` makes of it the solids that one walks on and drives into, and `Kit::shape` the picture, from the same points. The solids have the type `SOL_ROOF`: a triangle or a box with a sloping plane on top. Everything under that plane is solid, so the underside of something that leans outwards is only as exact as its lowest edge.
- What is on the sides of a shape is in `city/05o_dressing.inc`. A `TexFit` says how the texture lies on one side or on all: `Kit::shape` works out metres on the wall as always, and `TexFit::at` makes the place in the pattern of them, near and far. Sides have the numbers of the corners that they begin at. When corners come and go, `ShapeLines` remembers which side each one was (`Bend::from`) and takes the skins along. In a level these are lines of their own below the shape (`Level::extras`, `Level::extra`), so that no line gets longer than `Level::LINE`; between players a shape travels with them as one block (`Level::BLOCK`).
- A `WallFront` is a front of the city on a side of a shape. `FRONTS` and `FORMS` say what there is, how wide and high it can be, how far it goes into the wall and how many solid things stand before it. `ShapeBody::fronts` says whether all of them fit; `Level::check` asks it, so a change of the shape that leaves one without room is refused with its name. `Kit::sideFront` (`05_world/46j_shape_fronts.inc`) makes a small `Lot` up and calls `Kit::module`, as `Kit::raise` does for the city. `Kit::shape` leaves the wall open there, and the bare wall inside the front gets the finish of the shape. From afar the wall stays whole, with the flat picture on it.
- A `WallAbove` is what a side has above its ground floor: rows of windows and the edge of the roof. `ABOVES` says which kinds there are. `Kit::sideAbove` (`05_world/46j_shape_fronts.inc`) puts it together out of `windows`, `upperFloor`, `upperDress` and `roofEdge`, as `Kit::raise` does for a house; `Kit::shape` draws the wall of that side only up to there. `DressUp` (`city/06d_dress_up.inc`) fills in fronts and windows for a whole shape, with the colours and heights of `CityPlan::dress`.
- An object (`ED_OBJECT`) is a name, its parts are shapes that name it (`of`), and each copy is an `ED_STAND`. Parts are counted from the middle of the copy: `Level::placed` puts one into the city, `Level::inside` goes the other way. Tiles never see copies: `Level::unfolded` hands them the shapes. Changing a part builds the tiles of all copies again. Neither changes while it is locked (`Edit::locked`, `Level::shut`): a locked copy protects the parts of its object too, for every other copy.
- A level changes a building by its name in `Houses` (`city/06b_houses.inc`), which is its place in the plan of the city without any level: so changing one building never changes another. The tile of the city is then built again, near and far. A worker finds the changes in `Tile::made`, never in `gLevel`. What must stay as it is says `neededHouse` in `18_missions/06d_needed_houses.inc`.
- **What makes a place alive** (`ED_AMBIENT`, the kinds are `AMBIENTS` in `city/05g_ambient.inc`) needs no tile. `World::relist` puts the effects of the level behind those of the city in `W.emit`, where each has the number of its edit, and leaves out what the level switches off. Everybody's computer shows those for itself. Flocks, people and parked cars are run by the host out of the birds, people and vehicles that there are, so they reach guests like all others. They look at `W.ambients`, which changes whenever one of them does. Without a level the list is empty and no random number is drawn for it.

## Threads

| Thread | Work | Handover |
| --- | --- | --- |
| Main | Simulation, GL, window | |
| Tile workers (2 to 6) | `World::prepare` | Mutex-guarded queue; atomic `Tile::state` |
| Sound makers (3 to 8, startup only) | Render one-shot sounds and the tape | An atomic "ready" flag per sound |
| Radio | Composes music ahead of playback | Lock-free single-producer ring |
| Core Audio callback | `Mixer::render` | Reads an event ring and a triple-buffered `Scene` (`Post`); must not lock or allocate |
| Save writer | Writes the file, one short-lived thread per save | Atomic `busy` and `result` |

## Saves

- Location: `~/Library/Application Support/GRIDLOCK 02/save.txt`, plain text, one field per line. Melbourne has `melbourne.txt`; `city.txt` holds the last city flown to.
- **`Saves::file()` says which saved game it is:** one for each city, and one for each level, `levels/<id>.save.txt`.
- `SaveData::each` (`22_saves.inc`) is the only list of fields. Reading, writing and comparing all use it, so a new field needs one line there plus `Saves::take` and `Saves::apply`.
- Writes go to a temporary file, then `fsync`, then `rename`.
- Values are clamped on load. Unknown lines are skipped. A file that does not reproduce itself exactly is copied to `save.bad.txt`.
- It writes 0.5 s after notable progress, otherwise about once a minute, and on exit.

## Where to change common things

| To change | Look at |
| --- | --- |
| A job's giver, place, pay or prerequisites | `CITY_DEF` in `18_missions/03_job_list.inc`. `DEF` is what holds now, with the changes of a level: `Missions::follow` |
| Where a job of New York leads | `JOB_PLACES` in `city/05a_job_places.inc`. The scripts ask `jobAt` |
| What happens in a job | `Job::script` in `18_missions/07_job_scripts.inc` |
| What a stage of a new job can be | `STAGES` in `city/05b_made_jobs.inc`, `Job::madeStep` in `18_missions/08b_made_jobs.inc`, and `JobSheet::rows` in `22c_job_sheet.inc` |
| Vehicle handling | `VEH` in `07_vehicles/01_vehicle_specs.inc` and `Feel` in `09_crash/01_hulls_and_contacts.inc` |
| Key bindings | `mapKey` in `24_game.inc` and `enum Key` in `core/01_maths_and_input.inc`. Y is `Chat::KEY`. The list that TAB shows in the street is `keySheet` in `20_hud.inc` |
| Wanted level | `Police::watch` in `14a_police_actions/03_wanted_level.inc`, and `Police::raise` |
| Pickups | `PICKS` and `Places` in `17_places.inc` |
| Shop names and trades | `fascias` in `05_world/10_city_art.inc`, `melFascias` in `05_world/46b_melbourne_houses.inc` |
| What is sold where | `CityPlan::tradesAt` in `city/04_lot_plans.inc` for New York, `CityDef::trades` for other cities: a letter that stands twice is twice as likely. `deal` hands out the names |
| Shapes of shop fronts | `ShopShape` and the weights in `shopShape`, `05_world/13a_shop_fronts.inc`. Each shape draws itself near and far |
| Signs, awnings, shutters and hanging signs of shops | `shopLook`, `05_world/12_shop_parts.inc`, decides which shop gets which; `shopSign`, `shopAwning`, `shopShutter`, `shopHang` and `shopFrieze` draw them |
| Colour versions of a shop's name | `shopColours`, `05_world/12_shop_parts.inc`: the table there gives sets of colours per trade |
| Windows, cornices, bay windows and balconies of ordinary buildings | `upperLook`, `05_world/13b_upper_fronts.inc`, decides which building gets which. The patterns of windows themselves are drawn by `M_FACADE` in `02_render/02_scene_shaders.inc`; `UpperWin` is packed with the style in `facadeParam` |
| What the buildings of each city may have, and how often | `05_world/13c_city_styles.inc` (New York), `05_world/46b_melbourne_houses.inc` (Melbourne) |
| Bluestone, banded brick and render of Melbourne | `melLot` in `city/04a_melbourne_lots.inc` chooses `Lot::skin`, a `WallSkin`; `wallOf` and `facadeParam` hand it to the shaders `M_STONE` and `M_FACADE` |
| Parapets of Melbourne with urns, names and years | `melParapet` and `melDates`, `05_world/46b_melbourne_houses.inc` |
| Lanes of Melbourne: which are painted, murals, what stands on the walls | `laneWalls`, `melLaneArt` and `melLane`, `05_world/46c_melbourne_lanes.inc` |
| Towers of Melbourne: which front a tower gets, podiums, the towers beyond the edge | `melTowerFront` and `melBackdropWall`, `05_world/46d_melbourne_towers.inc`; `melPodium`, `city/04a_melbourne_lots.inc` |
| Verandahs and corner towers of Melbourne: which house gets one | `melVerandahKind` and `melHasTurret`, `05_world/46e_melbourne_ironwork.inc` |
| What a building can become | `HOUSE_USE` in `city/06a_level.inc`, `Houses::remake`, and `CityPlan::dress` in `city/04_lot_plans.inc` |
| What can make a place of a level alive | `AMBIENTS` in `city/05g_ambient.inc`. Effects: `07a_level_effects.inc`, `18a_drawing/01a_level_jets.inc` and `levelLights` in `05_world/50_lantern_lights.inc`; flocks and people: `11_street_life/12a_placed_flocks.inc` and `06a_placed_people.inc`; cars: `14f_placed_cars.inc`; sounds: `Ears::placed`; busier and quieter streets: `World::busy` |
| Stunt jumps of a level | `Finds::leap`, `Places::note` and `Places::flying` in `17_places.inc`, and `Editor::flown` |
| What can be put into a level | `PIECES` and `PROP_KEY`, `PICK_KEY` in `city/06a_level.inc`, `Kit` in `05_world/46f_level_pieces.inc`, and `Editor::shelf` in `23a_editor.inc` |
| Decals of a level | `DECALS` in `city/05i_decals.inc` (names, sizes), `Kit::decals_` in `05_world/46i_decals.inc` (pictures, by the same names), and the part `P_DECAL` of `02_render/02_scene_shaders.inc` (how they age) |
| Fronts for the sides of shapes | `FRONTS` and `FORMS` in `city/05o_dressing.inc`, `FrontTool` in `22p_front_tool.inc` |
| Windows and roofs for them, whole buildings | `ABOVES` in `city/05o_dressing.inc`, `DressUp` in `city/06d_dress_up.inc`, `WallTool` in `22p_front_tool.inc` |
| Shapes that are ready in the catalogue, and what they can be made of | `READY` and `SHAPE_LOOKS` in `city/05f_shapes.inc`; `Kit::shape` in `05_world/46f_level_pieces.inc` draws them; `PAINTS` in `22h_shape_tool.inc` |
| Cutting and painting what came with a map out of blocks | `Blocks` in `city/05e_structures.inc`, the steps `CUT` and `DYE` of `MapStep` |
| Adding, erasing and painting single blocks or an area | `Blocks::plan`, `run` and `back` there, the steps `ADD`, `RUB`, `TINT` and `SWAP`; the brush is `MapTool::lay` in `22e_map_tool.inc` |
| Copying, moving, turning and keeping parts out of blocks | `BlockPart` in `city/05k_block_parts.inc`, the steps `COPY`, `MOVE`, `GIVE` and `PUT`; `PartHand` and `PartFiles` in `22k_block_parts.inc`, the keys in `Editor::partKeys` |
| Copying, turning and keeping pieces of land | `LandPart` in `city/05r_land_parts.inc`, the steps `GIVE` and `LAY`; `LandHand` and `LandFiles` in `22q_land_parts.inc`, the keys in `Editor::landKeys` |
| How a kept thing is written to a file | `KeptFile` in `city/05p_kept_files.inc`; the folder and its limits are `KeptFolder` in `22k_block_parts.inc` |
| A new kind of `MapStep` | `MapStep` and `MapEdit` in `city/05q_map_steps.inc`, `pass` in `22a_session/01_messages.inc`, and its line of text in `city/06e_step_lines.inc` and [MAP_STEPS.md](MAP_STEPS.md) |
| Finding blocks that hang in the air, and closing holes | `LooseBlocks` and `BlockHole` in `city/05k_block_parts.inc`; `LooseList` in `22k_block_parts.inc` goes from one to the next |
| The trees of a map, one at a time | `Trees` in `city/05l_trees.inc`, the step `TREE` of `MapStep`, `TreeTool` in `22l_tree_tool.inc`. How one looks depends on its place in `CellMap::tree`, so nothing in that list ever moves up |
| One house of a map | `Homes` in `city/05m_homes.inc`, the step `HOUSE` of `MapStep`, `HomeTool` in `22m_home_tool.inc`. What the numbers of a `MapHouse` look like is up to `CityPlan::melLot`; a wall with `MapHouse::PAINTED` keeps exactly its colour |
| Streets and bridges that came with a map | `Adopt` and `Decks` in `city/05n_streets.inc`, the steps `ADOPT` and `DECK` of `MapStep`, `DeckTool` in `22n_deck_tool.inc`. A street that was taken over is a `MapRoad` with `made` and its old number; `Shaping::derive` works out its ground, and lays no footway over streets that are still the city's |
| Roads that pass over each other, or have heights of their own | `MapRoad::high`, and in `city/05d_shaping.inc` `Shaping::climb` (how high), `passes` and `stacks` (what is refused) and `look` (which road has the ground and which the deck, cell by cell); the step `HIGH_ROAD` of `MapStep`. Without such a road nearby everything is worked out as before, and `harness sums` prints digests to check that |
| Tunnels, tools for blocks on land, tools for land on blocks | `Tunnel`, `Earth` and `BlockStrokes` in `city/05s_tunnels.inc`, `05t_earthworks.inc` and `05u_block_strokes.inc`; the steps `TUNNEL`, `EARTH` and `MOULD`. See [BLOCKS_AND_LAND.md](BLOCKS_AND_LAND.md) |
| Water and puddles that somebody has painted | `Shaping::stroke` in `city/05d_shaping.inc`, `Pond` in `city/05h_water.inc` and `Lying` in `city/05h_puddles.inc`; drawn by `melWaters`, `05_world/46g_melbourne_waters.inc`, and `lain` in `02_render/02_scene_shaders.inc` |
| Radio stations | `ST_NAME` and `Band` in `08_audio/08_station_tunes.inc` |

## Running it without a window

Defining `GAME_TEST` before including `gridlock.cpp` removes `Window` and `main`. `tests/harness.cpp` uses this: it creates an offscreen OpenGL 4.1 context, calls `game.init()`, and drives `game.advance(dt)` and `game.draw(...)`. The player's save is never touched, because saving stays off unless `saves.open` is called.

`tests/run.sh` runs all of its scenes, and `tests/compare.sh` compares two versions of the game; [CONTRIBUTING.md](../CONTRIBUTING.md) explains when to use which. Logs and binaries go to `tests/build/`, which git ignores. The top of `harness.cpp` lists the single scenes.

With `TRACE` set, and always for races, the same scene with the same seed gives the same result, sound included, so a fault can be repeated exactly ([Debugging](../CONTRIBUTING.md#debugging)). `audio` is the exception. The harness makes that possible by loading tiles with one thread and waiting for them, by waiting for the start-up sounds and for the route on the radar, by starting the fade of a new tile at a fixed moment, and by switching off the renderer's automatic quality control.
