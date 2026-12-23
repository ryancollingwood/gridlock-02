# Next steps

Stages 0 and 1 of the [plan](REARCHITECTURE.md) are done. These are the tasks for stage 2, of which the first six are done. They are written so that each can be picked up on its own. Read [CONTRIBUTING.md](../CONTRIBUTING.md) first.

**For every task:** one small change per commit, and `tests/compare.sh` must report no difference unless the task says otherwise.

## Decide before starting stage 2

**Will you keep taking updates from upstream's single file?** Up to now that is still possible: the joined source differs from the original only in 15 comment lines. Stage 2 changes the code itself, so every later upstream update would have to be merged by hand. Ask OminousIndustries whether more updates are coming and whether they will share their own source parts.

## Order

| Task | Size | Needs |
| --- | --- | --- |
| ~~1. Move misplaced code~~ done | | |
| ~~2. Remove unused code, fix `fov`~~ done | | |
| ~~3. Give the player's state one owner~~ done | | |
| ~~4. Stop gameplay from depending on replays and cameras~~ done | | |
| ~~5. Separate simulation from drawing~~ done | | |
| ~~6. Give each layer a header~~ done | | |
| 7. Check dependencies automatically | Small | |

This is a sensible place to stop: the remaining task and stage 3 pay off mainly if the long-term goals are taken up.

## 1. Move misplaced code: done

Police functions, the skater's pose, parked lots, stunts, the shared state (`Snap`, `Hero`, effects, messages), bikes, vehicle collision and limp bodies now have sections of their own, marked with a letter. The order of the text did not change, so neither did the program.

Flat tyres, a rule for every vehicle, were then taken out of `Police` into `FlatTyres`, with no change in the scenes or in a separate run with flats forced on eight cars. `Police::step` still calls `flats.step`, because the order decides which noises and sparks come first.

## 2. Remove unused code, fix `fov`: done

Details are under C2 and C6 in [FINDINGS.md](FINDINGS.md). One unused feature was left in on purpose: `Life::hire`, which lets a job steer a person directly.

## 3. Give the player's state one owner: done

All 59 direct changes to `hero` from outside now go through named functions: `Hero` for money, health and weapons, `Police` for the wanted level, `Player` for place and direction. `tests/ownership.py` fails if a new one appears. Everybody may still read `hero`.

Two things to know when adding more functions like these:

- **Keep a formula in one expression.** The compiler merges a multiplication and an addition only within one expression, so passing in a finished product, as in `heal(rate * dt)`, can change the rounding. That is why `Police::warm` takes `rate` and `dt` separately.
- **`Police::forgive` is not `Police::clear`.** The first only sets the wanted level to zero, and `watch` clears the rest on its next turn.

## 4. Stop gameplay from depending on replays and cameras: done

Simulation files no longer use `recd`, `replay`, `cam` or `mcam`, and `tests/ownership.py` fails if one does. Two values in `snapshot/06_past_and_viewer.inc` take their place, and the game loop fills them in:

- **`gPast`**: the world at the end of the last tick, the tick counter, and the oldest tick that can still be replayed.
- **`gViewer`**: where the player is seen from, and whether a replay is on. Code that wants the camera turned calls `gViewer.turn` or `gViewer.turnAll`.

Things to know:

- **Camera wishes are carried out at the end of the tick**, and before the mouse is read for wishes from outside a tick.
- **Jobs and pickups still fill in `sk8.last`**, the record of the last trick. It belongs to gameplay; the replay only reads it.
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

## 7. Check dependencies automatically

`tests/headers.sh` already does this for `core`, `city` and `snapshot`, and `tests/ownership.py` for replays, cameras and the renderer. What is left is `sim`, `present` and `app`. Extend `ownership.py`, or add a script to `tests/` that lists which layer each file is in and fails when a file uses the globals of a layer above it. A text search is enough, but skip comments and local variables: `R`, `W`, `front` and `cam` are also ordinary names.

**Done when** it passes, runs from `tests/run.sh`, and fails on a deliberately added violation.

## Keeping the long-term goals possible

New levels, multiplayer and other operating systems are goals, **not current work**. While doing the tasks above, avoid making them harder.

### New or different levels

City-specific facts are spread over:

- `src/city/01_map.inc`, `04_lot_plans.inc` and `06_park_paths.inc`: the street grid, coastlines, bridge, park and New Jersey, as constants and formulas
- `src/05_world/`: parts 19 to 47 are nearly all particular places; parts 02 to 18 are mostly general city building
- `src/02_render/11_mirror_and_buffers.inc`: water heights chosen by map position
- `src/18_missions/03_job_list.inc`, `src/18_missions/08_side_work.inc` and `src/17_places.inc`: positions of jobs, routes and pickups

**For now:** do not add map positions to general code. Keep them in tables near the ones above. A sensible first experiment, when the time comes, is new jobs in the existing city, then a small test map.

### Other operating systems

Direct use of macOS is limited to `03_text.inc` (lettering and drawing), `08_audio/11_mixer.inc` and `08_audio/13_sound_diary_and_output.inc` (sound output), `22_saves.inc` (home folder), `24_game.inc` (window, keys, clock), `19_ink.inc`, and a few drawing calls in `04a_vehicle_printing.inc` and five painting parts of `05_world/`.

**For now:** do not add macOS calls anywhere else. Draw through `Paint`. `Mixer::render` already takes plain buffers; keep it that way.

### Multiplayer

It needs one state object instead of globals, no single `hero`, and tasks 3 to 5 finished.

**For now:** pass the player or vehicle into new functions instead of reading `hero` inside them, when that is just as easy. Do not assume two computers will calculate the same result; that has only been shown for one machine.
