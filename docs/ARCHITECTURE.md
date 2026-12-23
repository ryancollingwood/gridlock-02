# GRIDLOCK '02: how the code fits together

Notes for finding your way around `gridlock.cpp` (74,537 lines, 3.3 MB). Line numbers refer to commit `145bb97`; if they have drifted, search for the names.
See [FINDINGS.md](FINDINGS.md) for review results and [REARCHITECTURE.md](REARCHITECTURE.md) for a proposed restructuring.

## The short version

- One C++17 file, macOS only, no assets and no third-party libraries. Everything is generated at startup.
- It renders with OpenGL 4.1 core, plays sound through Core Audio, and draws text with Core Text and Core Graphics. Cocoa is called through the Objective-C runtime, so there is no Objective-C source.
- The world advances in fixed 1/120 s ticks. Drawing blends the last two ticks.
- Subsystems are global singletons that refer to each other directly.
- The file is an amalgamation. Comments still name the original parts (such as `64_police.inc`), which are not in this repository.

## Section map

| # | Section | Line | Main types and globals |
| --- | --- | --- | --- |
| 1 | Core math | 79 | `vec3`, `quat`, `mat4`, `Rng`, `Input`, `gTime` |
| 2 | Renderer | 395 | `Mesh`, `MB` (mesh builder), GLSL sources, `Renderer R`, `Env gEnv` |
| 3 | Signage and text | 3498 | `Paint`, `Atlas gAtlas`, `UI ui` |
| 4 | The map | 3820 | `RoadMap gMap`, blocks, roads, lanes, signals, terrain |
| 5 | The world | 5183 | `Kit` (builds geometry), `Tile`, `World W`, `EventBus gEvents` |
| 6 | Characters | 28438 | `Skel`, `Look`, skinning, poses, clips |
| 7 | Vehicles | 30893 | `VehSpec`, `Vehicle`, `Garage cars`, `Snap`, `Hero hero`, `Fx fx`, `Dash gDash` |
| 8 | Audio | 37990 | `Foley`, `Noises`, `Band`, `Radio`, `Mixer`, `Audio snd`, `Ears ears` |
| 9 | Driving and crashing | 44164 | `Shell`, `Contacts`, `Crash crash`, `BikeSim` |
| 10 | Computer drivers | 48457 | `Streets streets`, `Pilot` |
| 11 | Street life | 49266 | `WalkNet`, `Life life`, the `Traffic` declaration |
| 12 | Police and armed people | 53670 | `Actor`, `Squad`, `Police police` |
| 13 | Skating | 53864 | `Skater sk8`, `DT` |
| 14 | The player | 55441 | `Player player`; most `Police` method bodies are here too |
| 15 | Replay and camera | 60381 | `Recorder recd`, `Replay replay`, `ChaseCam cam`, `ModeCam mcam` |
| 16 | Traffic | 62783 | `Traffic` method bodies |
| 17 | Things to find | 64898 | `Places places`, pickups, stunt jumps |
| 18 | Missions | 65960 | `DEF` (the job table), `Missions missions` |
| 19 | Ink | 68955 | `Ink ink`, flat drawing for the HUD and menus |
| 20 | HUD | 69842 | `Hud hud` |
| 21 | City plan | 71335 | `Chart chart`, radar and full map |
| 22 | Saved progress | 72264 | `SaveData`, `Saves saves` |
| 23 | Front end | 72639 | `Tally`, `Front front` |
| 24 | Game loop and window | 73544 | `Game game`, `Pacer`, `Window window`, `main` |

About a third of the file (lines 5183 to 27730) is geometry and sign painting for the city.

## Startup

`main` → `Window::run` (74452):

1. `Window::open` creates the window and GL context.
2. `Saves::open` reads the save file and applies the options.
3. `Game::init` (73558) compiles shaders, paints the atlas, builds distant geometry for all 539 tiles, loads the tiles around home, and starts the sound-synthesis threads.
4. `Game::warm` (73596) draws one of everything so the driver finishes its shaders behind the loading screen.
5. `Audio::start` opens the output device and starts the radio thread.

## One frame

`Window::picture` → `Game::frame` (73936) → `advance`, `mix`, `draw`.

- **`advance`** (73869) handles menu keys, then either steps the replay or runs 0 to 8 ticks. Frame time is capped at 50 ms, so below 20 fps the game slows down rather than skipping.
- **`tick`** (73706) runs in this order: player, skater, traffic, parked lots, police, vehicle physics, pedestrians, missions, cleanup (`nobodys`, `sane`). It then writes a `Snap`, records it, and steps effects.
- **`mix`** passes what the camera can hear to the audio thread.
- **`draw`** queues meshes and lights, renders, then paints the HUD or menu.

### Rules to keep when changing things

- **`Snap` (34997) is the boundary between simulation and drawing.** Live view and replay both draw from it. Anything that moves and must appear in replays belongs there. `Recorder` static-asserts the order of its arrays.
- **Events last one tick.** Push with `gEvents.push`; read `gEvents.last`, never `now`. The queue drops events past 256 per tick.
- **Vehicle slots are reused.** Keep the index together with `gen` and check both. `VEH_MAX` is 72 and `Garage::spawn` returns -1 when full.
- **Indices into `W.sol`, `W.rails` and `W.props` are valid only while their tile is loaded.**
- **`Input::hit` is true for one tick**, and is cleared inside the tick loop.
- **`gTime` rewinds during replay** and is restored by `endReplay`.
- **`Game::sane` hides NaNs** by removing the affected car or person, or by moving the player back. When debugging physics, put a breakpoint there.

## Coordinates

Metres; x is east, z is south, y is up. 47th Street is z = 0. Manhattan covers 34th to 60th Street and 12th to 1st Avenue; New Jersey is at negative x.

## Streaming

`World::stream` (28290) runs every frame. Tiles go `EMPTY → QUEUED → BUILT → LIVE`.

- Within 150 m a tile is built in full by a worker thread (`prepare`); beyond 230 m it is dropped.
- Only the main thread calls `commit` (GL upload, collision grid) and `drop`.
- Normally one tile is committed per frame, plus any within 12 m. With `block = true`, or if the tile under the player is missing, the main thread waits.
- `hold` stops tiles being dropped during a replay.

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

- Location: `~/Library/Application Support/GRIDLOCK 02/save.txt`, plain text, one field per line.
- `SaveData::each` (72288) is the only list of fields. Reading, writing and comparing all use it, so a new field needs one line there plus `Saves::take` and `Saves::apply`.
- Writes go to a temporary file, then `fsync`, then `rename`.
- Values are clamped on load. Unknown lines are skipped. A file that does not reproduce itself exactly is copied to `save.bad.txt`.
- It writes 0.5 s after notable progress, otherwise about once a minute, and on exit.

## Where to change common things

| To change | Look at |
| --- | --- |
| A job's giver, place, pay or prerequisites | `DEF` (search `the jobs: who gives them`) |
| What happens in a job | `Missions::script`, the `switch (cur)` at 67153 |
| Vehicle handling | `VEH` table (30929) and `Feel` (44175) |
| Key bindings | `mapKey` (73974) and `enum Key` (346) |
| Wanted level | `Police::watch` (58555) and `Police::raise` |
| Pickups | `PICKS` (65045) and `Places` |
| Radio stations | `ST_NAME` (41042) and `Band` |

## Running it without a window

Defining `GAME_TEST` before including `gridlock.cpp` removes `Window` and `main`. `tests/harness.cpp` uses this: it creates an offscreen OpenGL 4.1 context, calls `game.init()`, and drives `game.advance(dt)` and `game.draw(...)`. The player's save is never touched, because saving stays off unless `saves.open` is called.

Run everything with `tests/run.sh`, or add `asan` or `tsan` for the sanitizers. Logs and binaries go to `tests/build/`, which git ignores. The top of `harness.cpp` lists the single checks.
