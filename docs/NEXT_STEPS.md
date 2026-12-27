# Next steps

Stages 0 and 1 of the [plan](REARCHITECTURE.md) are done. So are all seven tasks of stage 2, described below. The notes say what to know before changing those areas. Read [CONTRIBUTING.md](../CONTRIBUTING.md) first.

**For every task:** one small change per commit, and `tests/compare.sh` must report no difference unless the task says otherwise.

## Updates from upstream

Stage 2 changed the code itself, so a later version of upstream's single file can only be merged by hand. It is still worth asking OminousIndustries whether more updates are coming and whether they will share their own source parts.

## Order

| Task | Size | Needs |
| --- | --- | --- |
| ~~1. Move misplaced code~~ done | | |
| ~~2. Remove unused code, fix `fov`~~ done | | |
| ~~3. Give the player's state one owner~~ done | | |
| ~~4. Stop gameplay from depending on replays and cameras~~ done | | |
| ~~5. Separate simulation from drawing~~ done | | |
| ~~6. Give each layer a header~~ done | | |
| ~~7. Check dependencies automatically~~ done | | |

**Stage 2 is complete, and this is a sensible place to stop.** Stage 3 in the plan, separate compilation, pays off mainly if the game is to run on other systems.

## 1. Move misplaced code: done

Police functions, the skater's pose, parked lots, stunts, the shared state (`Snap`, `Hero`, effects, messages), bikes, vehicle collision and limp bodies now have sections of their own, marked with a letter. The order of the text did not change, so neither did the program.

Flat tyres, a rule for every vehicle, were then taken out of `Police` into `FlatTyres`, with no change in the scenes or in a separate run with flats forced on eight cars. `Police::step` still calls `flats.step`, because the order decides which noises and sparks come first.

## 2. Remove unused code, fix `fov`: done

Details are under C2 and C6 in [FINDINGS.md](FINDINGS.md). One unused feature was left in on purpose: `Life::hire`, which lets a job steer a person directly.

## 3. Give the player's state one owner: done

All 59 direct changes to `hero` from outside now go through named functions: `Hero` for money, health and weapons, `Police` for the wanted level, `Player` for place and direction. `tests/ownership.py` fails if a new one appears. Everybody may still read `hero`.

Two things to know when adding more functions like these:

- **Keep a formula in one expression.** `gridlock.cpp` tells the compiler to round every step as written (`FP_CONTRACT OFF`), so the order of the steps still counts: passing in a finished product, as in `heal(rate * dt)`, can change the rounding. That is why `Police::warm` takes `rate` and `dt` separately.
- **`Police::forgive` is not `Police::clear`.** The first only sets the wanted level to zero, and `watch` clears the rest on its next turn.

## 4. Stop gameplay from depending on replays and cameras: done

Simulation files no longer use `recd`, `replay`, `cam` or `mcam`, and `tests/ownership.py` fails if one does. Two values in `snapshot/06_past_and_viewer.inc` take their place, and the game loop fills them in:

- **`gPast`**: the world at the end of the last tick, the tick counter, and the oldest tick that can still be replayed.
- **`gSeat->viewer`**: where the player is seen from, and whether a replay is on. Code that wants the camera turned calls `gSeat->viewer.turn` or `gSeat->viewer.turnAll`.

Things to know:

- **Camera wishes are carried out at the end of the tick**, and before the mouse is read for wishes from outside a tick.
- **Jobs and pickups still fill in `gSeat->sk8->last`**, the record of the last trick. It belongs to gameplay; the replay only reads it.
- **There is still one viewer.** Two players would need one each.

## 5. Separate simulation from drawing: done

Everything that moves is now drawn in `src/18a_drawing/`, which comes after all the rules. No simulation file mentions the renderer, and `tests/ownership.py` fails if one does. The functions moved whole and are called in the same order, and the scenes compare as the same.

Things to know:

- **`bikeWrite` changes state while writing a snapshot** (`09_crash/11_bike_tick_and_snapshot.inc`). It also runs from `bikeSnap`, so calling it more or less often changes the result.
- **Poses stayed with the simulation**, because it uses them too: `riderSkel`, `carSkel` and `passengerSkel` in `09_crash/12_riders.inc`.
- **`CarShapes` holds the sizes of car parts** that the rules need, for example when a part breaks off. `CarArt::init` measures them from the finished models, so the models must be built before the first tick.
- **`Fx` keeps the particles, `EffectsArt` draws them.** Rings in puddles are kept in `fx.rip` and handed to the renderer once per picture. The puddles themselves are in `gPuddles`.
- **Drawing still reads the live simulation** for some things that are not in `Snap`, such as parked cars and pickups. Drawing on another thread or computer would need those in the snapshot.
- **The replay's camera planner still reads the sun's direction from the renderer.** It chooses camera angles and is not part of the simulation.

## 6. Give each layer a header: done

`src/core.h`, `src/city.h` and `src/snapshot.h` each list at the top what the layer offers. They compile without the rest of the game, and `tests/headers.sh`, which `tests/run.sh` starts first, fails if one no longer does or takes in a layer it may not use. [ARCHITECTURE.md](ARCHITECTURE.md#the-three-headers) describes them.

What moved, besides whole sections:

- **The plan of the city left `Kit`**: lots, corners, signal heads, kerbs and parking spaces are in `CityPlan`, the paths of the park in `ParkPlan`.
- **`World` no longer holds meshes.** They are in `TileArt` and `PropArt`, and `drawCity` draws them.
- **The recorder came from the replay section**; cutting and filming replays stayed there.

Things to know:

- **The parts are still `.inc` files with `static` globals**, meant for one compilation. Two `.cpp` files that include the same header would each get their own `gMap` and `hero`. That is work for stage 3.
- **Tile loading is only half in the layer.** `city.h` declares it, section 5 defines it. A program with `city.h` alone can ask the plan and the map, but cannot load tiles.

## 7. Check dependencies automatically: done

`tests/layers.py` knows the layer of every file and fails when one uses a type, constant, function or global from a layer above it. `tests/run.sh` runs it before building. `tests/layers.py --list` shows the layers.

It found five things that the rules used but that lived in files for drawing or replays. They moved, unchanged:

| What | From | To |
| --- | --- | --- |
| `Beat`, `Moment`: what was worth seeing again | Replay | `14e_beats.inc` |
| `CarShapes`, `driverSkel`, `crewLook`: sizes of car parts, who sits at the wheel | `CarArt` | `07_vehicles/03a_car_shapes_and_drivers.inc` |
| `DECK_Y`, `BOARD_HALF`: size of the skateboard | The model of the board | `06_people/01_skeleton.inc` |
| `curve`: lookup in a table, used for the length of a step | The model of heads | `06_people/01_skeleton.inc` |

Things to know:

- **The exceptions are listed in the script, with reasons.** Gameplay may call `snd.play`, `snd.at` and `snd.step`; the building of tiles is defined above `city`.
- **It is a text search.** Where a file has a variable with the same name as a global, such as `R` or `front`, only `global.member` is checked. `--list` shows what is skipped. Stage 3 would let the compiler enforce the layers instead.
- **`CarShapes` is declared with the rules but still filled in by `CarArt::init`**, from the finished models. The check does not see that kind of dependency: data that a higher layer must provide first.

## Keeping the long-term goals possible

Multiplayer has begun, and so has a map of Melbourne. Other operating systems follow as part of the multiplayer plan. Avoid making any of them harder.

### New or different levels

The plan for making levels and maps inside the game is in [LEVEL_EDITOR_PLAN.md](LEVEL_EDITOR_PLAN.md).

City-specific facts are spread over:

- `src/city/01_map.inc`, `04_lot_plans.inc` and `06_park_paths.inc`: the street grid, coastlines, bridge, park and New Jersey, as constants and formulas
- `src/05_world/`: parts 19 to 47 are nearly all particular places; parts 02 to 18 are mostly general city building
- `src/02_render/11_mirror_and_buffers.inc`: water heights chosen by map position
- `src/18_missions/03_job_list.inc`, `src/18_missions/08_side_work.inc` and `src/17_places.inc`: positions of jobs, routes and pickups

**For now:** do not add map positions to general code. Keep them in tables near the ones above. A second map now exists; [ARCHITECTURE.md](ARCHITECTURE.md#the-second-city) lists what it needed. A third would be easier if the tests for `melbourne()` became a table for each city.

### Other operating systems

Window, keys, mouse, clock and sound output are behind `src/platform.h`, with one version for Cocoa and one for SDL 3. Files, memory and random numbers are in `src/platform/system.inc`, sockets in `src/net/`; both know Windows too. Outside them, direct use of macOS is limited to `03_text.inc` (lettering and drawing), `19_ink.inc` (type for the screen), the icon in `24_game.inc`, and a few drawing calls in `04a_vehicle_printing.inc` and five painting parts of `05_world/`.

The game runs on Windows with SDL 3. `src/platform/lettering_windows.inc` gives it the drawing and lettering functions of macOS that it uses. It runs on Android with SDL 3 and OpenGL ES: see [ANDROID.md](ANDROID.md). It also runs on Linux with SDL 3, with the lettering made for Android: see [CONTRIBUTING.md](../CONTRIBUTING.md#on-linux). What is missing there is somebody who plays it on a real screen with sound, and with players on other systems.

**For now:** do not add macOS calls anywhere else. Draw through `Paint`. `Mixer::render` already takes plain buffers; keep it that way.

### Multiplayer

Under way since 2026-12-23, on the branch `multiplayer`: see [`MULTIPLAYER.md`](MULTIPLAYER.md).

**In all other work:** in code about the player use `gSeat->hero`; in code about the city, do not add new places that assume there is one player. Do not assume two computers will calculate the same result; that has only been shown for one machine.
