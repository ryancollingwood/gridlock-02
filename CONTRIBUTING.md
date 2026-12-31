# Working on GRIDLOCK '02

You need a Mac with Apple's Command Line Tools (`xcode-select --install`), and Python 3 for `tools/join.py`. Windows, Linux and Android work too: see [Build](#build).

| Read | For |
| --- | --- |
| [AGENTS.md](AGENTS.md) | The essentials on one page |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | How the game works, where things are, and rules that are easy to break |
| [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md) | Tasks ready to pick up, with a definition of done for each |
| [docs/LEVEL_EDITOR_PLAN.md](docs/LEVEL_EDITOR_PLAN.md) | The plan for making levels and maps inside the game |
| [docs/EDITOR_INTERFACE_PLAN.md](docs/EDITOR_INTERFACE_PLAN.md) | The plan for a calmer screen of the level editor |
| [docs/LEVEL_DATA.md](docs/LEVEL_DATA.md) | What levels and maps hold, how they are stored, and what loading them costs; with the example level |
| [docs/MAP_STEPS.md](docs/MAP_STEPS.md) | Checking and changing maps from a script, without the game |
| [docs/BLOCKS_AND_LAND.md](docs/BLOCKS_AND_LAND.md) | Block tools on land, land tools on blocks, and tunnels |
| [docs/SLOPED_BLOCKS.md](docs/SLOPED_BLOCKS.md) | Options for smooth slopes that travel with blocks. Nothing of it is built |
| [docs/MINECRAFT_LAYERS.md](docs/MINECRAFT_LAYERS.md) | Minecraft worlds with tunnels and places over each other: what the converter keeps, and what is lost |
| [docs/REARCHITECTURE.md](docs/REARCHITECTURE.md) | Why the code is being restructured, and how far that should go |
| [docs/FINDINGS.md](docs/FINDINGS.md) | Known problems, and what has and has not been checked |
| [docs/CONTRIBUTORS.md](docs/CONTRIBUTORS.md) | Who contributed what, and how to credit work from elsewhere |

## Build

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

A full build takes about 8 seconds, so there is no build system.

### With SDL 3 instead of Cocoa

Window, keys, mouse and sound can also go through [SDL 3](https://libsdl.org), which is how the game runs on Windows. On a Mac, with SDL installed (`brew install sdl3 pkgconf`):

```sh
clang++ -std=c++17 -O2 -DGRIDLOCK_SDL gridlock.cpp -o gridlock-sdl \
  $(pkg-config --cflags --libs sdl3) -framework OpenGL \
  -framework CoreText -framework CoreGraphics -framework CoreFoundation
```

### On Windows

Build dependencies:

- [LLVM / clang](https://releases.llvm.org). Microsoft's own compiler does not take the source: it refuses the long shader strings and some array expressions.
- Visual Studio (2019 or later) C++ Build Tools with a Windows SDK, supplying the MSVC linker/CRT and Windows libraries
  (`opengl32`, `user32`, `shell32`, `dwrite`, `gdiplus`, `ws2_32`).
- `SDL3-devel-…-VC.zip` from the [releases of SDL 3](https://github.com/libsdl-org/SDL/releases), unpacked into `build/sdl3`. Tried with 3.4.22.

Optional test dependencies (for `tests/run.sh` and `tests/net.sh`):

- [Git for Windows](https://git-scm.com/download/win) (Git Bash)
- [Python 3](https://www.python.org/downloads/windows/) (`python` on `PATH`)

In PowerShell, `tools/install-windows-deps.ps1` checks and installs these dependencies (via `winget` and the official SDL 3 release zip, SHA-256 verified). Windows does not run scripts by default; `-ExecutionPolicy Bypass` allows this one, this time:

```powershell
powershell -ExecutionPolicy Bypass -File tools\install-windows-deps.ps1                 # build dependencies (LLVM, VS Build Tools, SDL 3.4.22)
powershell -ExecutionPolicy Bypass -File tools\install-windows-deps.ps1 -WithTestDeps   # also Git for Windows and Python 3
powershell -ExecutionPolicy Bypass -File tools\install-windows-deps.ps1 -CheckOnly      # report what is installed without changing anything
powershell -ExecutionPolicy Bypass -File tools\install-windows-deps.ps1 -SkipToolchain  # fetch/verify SDL 3 only
```

Setup adds LLVM to your user `PATH` when it is missing from the saved `PATH`, and makes it available inside the script immediately.
Open a new terminal after setup so the build command below can find `clang++`: a script launched with `powershell -File` cannot update its calling shell.
`-CheckOnly` leaves `PATH` unchanged and reports LLVM installed outside `PATH`.

In PowerShell, with the version you have:

```powershell
$sdl = "build/sdl3/SDL3-3.4.22"
clang++ -std=c++17 -O2 -DGRIDLOCK_SDL gridlock.cpp -o build/gridlock.exe "-I$sdl/include" "-L$sdl/lib/x64"
Copy-Item "$sdl/lib/x64/SDL3.dll" build
build/gridlock.exe
```

Progress is saved in `%APPDATA%\GRIDLOCK 02`. `tests/run.sh` and `tests/net.sh` run in Git Bash, with `release` and `asan`; `tests/compare.sh` still needs a Mac.

- `long` has only 32 bits on Windows. Use `Big` for points and earnings, which a save may hold up to 1e12 of.
- Windows takes some short words for itself, `near` and `FAR` for example. `src/net/00_winsock.inc` gives them back; add a word there if a new name does not compile.
- The libraries of Windows that the game needs are named by `#pragma comment(lib, …)` in `gridlock.cpp` and `src/net/00_winsock.inc`, so the commands here and `tests/system.sh` do not list them.
- Paths are UTF-8 everywhere in the game. What `main` is given is not, so it asks `wordsSaid()` in `src/platform/restart.inc` instead.
- `src/platform/lettering_windows.inc` has the functions of Core Graphics and Core Text that the game uses, made with GDI+ and DirectWrite. A new one needs adding there. So does a new font: `WIN_FONTS` says what stands in for each font of the Mac. Some stand-ins come with Office; build with `-DGRIDLOCK_PLAIN_FONTS` to see the signs as somebody without it does.
- An OpenGL function that the game has not used before needs an entry in `src/platform/gl_windows.inc`.

### On Linux

You need clang, the development files of OpenGL (`libopengl-dev` and `libgl-dev` on Ubuntu) and SDL 3 (`libsdl3-dev`, or built from [its source](https://github.com/libsdl-org/SDL) where the system has no package yet, as on Ubuntu 24.04):

```sh
clang++ -std=c++17 -O2 -DGRIDLOCK_SDL gridlock.cpp -o gridlock \
  $(pkg-config --cflags --libs sdl3) -lOpenGL -pthread
./gridlock
```

- Progress is saved in `~/.local/share/GRIDLOCK 02`, painted signs in `~/.cache/GRIDLOCK 02`; `XDG_DATA_HOME` and `XDG_CACHE_HOME` count.
- Signs are lettered as on Android, by `src/platform/lettering_plain.inc`. The program looks for the folder `fonts` beside itself and in the two folders above.
- **The tests** need no SDL and no screen, only `libegl-dev` and `libopengl-dev`: `tests/run.sh` works as on a Mac. Without a graphics chip the processor draws, and a picture takes seconds; `tests/run.sh release --draw-every=600` then draws only one in ten simulated seconds, and still plays every tick. `--draw-size=quarter` makes those pictures smaller, which takes about a quarter of the time. That is for tests alone: the game always draws all it can.
- `tests/compare.sh` still needs a Mac.

### On Android

You need the Android SDK with platform 36, build tools 36.0.0 and NDK 27.2.12479018, a Java development kit (17 or later), CMake, Ninja and Gradle 9.5 or later. Homebrew CMake and Ninja are picked up automatically even if `$ANDROID_HOME/cmake` is not installed. With `ANDROID_HOME` set to the SDK:

```bash
android/get-sdl.sh
cd android && gradle assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

`get-sdl.sh` fetches the source of SDL 3 once. The debug version is compiled with `-O2` too, so it is the one to try. The game runs on `arm64-v8a` only.

- `src/platform/gl_es.inc` puts right what OpenGL ES does otherwise. Shaders must compile as `#version 310 es`: no implicit conversion from whole numbers, no `gl_ClipDistance`. `gradle assembleDebug -PglTalk=1` writes what the driver complains about to `adb logcat`.
- `src/platform/lettering_plain.inc` has the functions of Core Graphics and Core Text that the game uses. A new one needs adding there. The fonts are in `fonts/`; `PLAIN_FONTS` says which stands in for which, and `tools/fonts.cpp` measures how much to stretch them. To see the signs as on Android without a phone, build the SDL version on a Mac with `-DGRIDLOCK_PLAIN_TYPE`, without the frameworks for lettering, and start it from the project folder.
- `src/23b_touch.inc` has the buttons. A finger presses the same keys as a keyboard, so the rules need nothing new. `ink.glass` tells the HUD to keep the lower corners free.
- `GRIDLOCK_SMALL` halves the pages of signs and the shadow maps.
- What goes to `stderr` ends up in `files/log.txt`: `adb shell run-as game.gridlock02 cat files/log.txt`.
- On macOS, the Android 15 emulator with plain `-gpu host` exposes only OpenGL ES 3.0. Pass `-feature GuestAngle` so it exposes OpenGL ES 3.1 through MoltenVK:

```bash
"$ANDROID_HOME/emulator/emulator" -avd pixel_api35 -gpu host -feature GuestAngle -no-audio -no-snapshot-save
```

#### Testing on Android

Build with `-PtestHook=1` to compile in the opt-in test hook (`src/24_test_hook.inc`). Normal Android, Mac and Windows builds compile it out completely.

```bash
cd android && gradle assembleDebug -PglTalk=1 -PtestHook=1
cd .. && python3 tests/android.py --headless
```

- `tests/android.py` reuses an attached `arm64-v8a` device or starts the `pixel_api35` AVD (`-gpu host -feature GuestAngle`), installs the APK, and clears app data. With several devices attached, name one with `--serial`. On a real device that has the game it asks first, because the saved games go too; `--wipe` answers yes.
- It drives the game with real `adb shell input` taps, swipes and back/home keys, and uses the hook's `files/test_state.txt` telemetry and `files/test_cmd.txt` multi-touch commands (routed through `Window::event()`) for simultaneous stick and button gestures.
- It verifies title menu entries (and that `MULTIPLAYER` and `LEVELS` stay hidden), going from one page of the menu straight to the next, moving the stick and a button to another place and finding them there after a restart, fine steering on the board, gas and brake with the stick, the map as close as 300 feet, setting and clearing a pin, on-foot walking/jumping/punching/camera drag, skateboarding and a kickflip, approaching and stealing a car, driving with horn and braking, two-finger map pinch zoom, VHS replay, background save and force-stop reload (`CONTINUE`), flying to Melbourne, Melbourne walking/skating and save persistence, and flying back to New York.
- It fails on non-zero OpenGL errors, `Game::sane` rescues, crashes and ANRs of the game in `adb logcat`, or shader errors in `files/log.txt`, and writes screenshots and logs to `tests/build/android/`. After a failure the whole log of the device is there as `logcat_failed.log`.

[docs/ANDROID.md](docs/ANDROID.md) says why things are as they are.

## How the source is laid out

`gridlock.cpp` includes three layer headers and then the sections in `src/`, in order. A letter, as in `14a_police_actions`, marks a section taken out of the numbered one before it; the numbers match the headings in the code. A large section is a list of includes for the parts in its folder, each with a remark saying what is in it. To find something, read those lists or search `src/`.

- **It is all one compilation.** A part can use only what is included before it. Code that needs something later is declared early and defined later; for example, `Police` is declared in `src/12_police.inc` and its functions are in `src/14a_police_actions/`.
- **Some parts are pieces of one struct**, marked `inside struct …`. They do not make sense alone, and editors may show false errors in them.
- **Section files that list parts contain only includes.** Put code and comments in the parts.
- To add a part, create the file and add its include line where it belongs. `tools/join.py` joins everything into one file and stops with an error if an included part is missing.

- **`core.h`, `city.h` and `snapshot.h` come first** and stand on their own. The comment at the top of each lists what it offers. A new part there may use only what the header includes; `tests/headers.sh` checks it.
- **`platform.h` is what the game asks of the system** for window, keys, mouse and sound. `src/platform/mac.inc` and `src/platform/sdl.inc` each do all of it; a change to `src/platform/interface.inc` needs both, so build both. `src/platform/apple_info.inc` holds the name macOS shows for either. `src/platform/system.inc` has files, random numbers and memory, for macOS, Windows and Android. Put no game rules there.
- **A level lies on top of a city.** `gLevel` is a list of edits and `gLevel.on` says whether there is one. Change it only through `workshop`, which knows the limits and undo. Without a level there must be no difference: `tests/compare.sh` has to say `same`.
- **There are two cities.** `gCity` says which one is loaded. What is true of one of them only is in its `CityDef`: ask `cityDef()`, `keepLeft()` or `cellLand()`. `melbourne()` is for the jobs and quests alone, which belong to one city: players will make maps of their own, and those are neither of the two. There are three exceptions, all of them things that only Melbourne itself has: `Traffic::carFree` and what follows from it in `Traffic::survey`, which know streets by their names; the lanes behind the houses, which only `melbourneStyle()` dresses (`cityStyle()`); and the list of houses that a level may change (`06b_houses.inc` and whoever asks it), because on a map of one's own the houses are changed in the map. `gCity` is set before `game.init()` and never changes while the game runs; flying to the other city starts the program again. Changes for Melbourne must leave New York as it was: `tests/compare.sh` plays both, and must say `same` for the scenes in New York. What the buildings of a city may have stands in its own table, `src/05_world/13c_city_styles.inc` for New York and `src/05_world/46b_melbourne_houses.inc` for Melbourne: put a new part into the table of the city it belongs to and leave its share in the other at nothing. The scene `looks` of `tests/run.sh` compares all ordinary buildings of New York with `tests/looks_new_york.txt` and names the blocks that changed. If you meant to change them, run `build/harness-release looks write` in `tests/` and commit the new file along with the change.

## Which check to run

| You changed | Run | Expect |
| --- | --- | --- |
| Only comments, or where code lives | `tests/compare.sh` | `the compiled programs are identical` |
| Structure, but not behaviour | `tests/compare.sh`, then `tests/run.sh asan` | World, sound and picture `same` in every scene |
| Behaviour, on purpose | `tests/run.sh` and `tests/run.sh asan`, then play the part you changed | All `ok` |
| Threads, tile loading or audio hand-over | `tests/run.sh tsan` as well | All `ok` |
| Anything that other players see, or the network | `tests/run.sh asan`, which ends with `tests/net.sh asan`; then `tests/run.sh`: `tests/net.sh release` alone would play a harness built before the change | All `ok` |

Every `tests/run.sh` begins with three quick checks. `tests/headers.sh` fails if a layer header no longer compiles alone. `tests/layers.py` fails if a file uses something from a layer above its own; a new section needs an entry at the top of that script. `tests/ownership.py` fails if code outside `Hero`, `Police` and `Player` changes the player's state directly, or if gameplay draws or uses the recorder, the replay or a camera. The top of that file says what to use instead.

`tests/minecraft.py` is for the converter in `tools/minecraft/`: it converts a small made-up world and looks what became of its tunnels, hills and bridges. It needs numpy and scipy, takes a few seconds, and is not part of `tests/run.sh`. Run it when you change a rule.

`calls` rings the police and checks which car is sent.

Forty scenes are about levels, and can be run alone with a seed, for example `tests/build/harness-release editor 1`: `levels` (files, also damaged ones), `moved` (every job in a level that has moved it, `moved 5 90`), `made` (a new job with every kind of stage; `made 2 4` with four players), `build` (things come and go around a player), `placed` (traffic goes round them), `closed` (a wall across a street empties it), `leaps` (a stunt jump of a level), `editor` (the keys of somebody who builds), `solids` (blocks with a sloping top: what they are to feet, wheels and rays), `shapes` (what a shape is made of, and the lines, limits and keys for it), `dome` (a dome is built with keys and clicks, becomes an object, is walked over and skated down), `lock` (shapes and objects that nobody can change: with three players, undo, the file and the keys), `texture` (size, place and turn of the texture on a shape: lines, sides that come and go, the picture near and far, the keys), `fronts` (shops and doors of the city on the sides of shapes: lines, where they fit, corners that come and go, the picture, the keys), `walls` (rows of windows, roofs, and shapes dressed like buildings in place of houses of New York; `LOOK=folder` puts the pictures there, `TIME=1` prints how long tiles take), `mixed` (tools used on what other tools have made: decals on objects, paint in puddles), `houses` (buildings of the city are changed), `building` (several people change one level), `finds` (tapes, pickups and saved games), `own` (a level on a map that somebody has made), `shaping` (how a map is changed), `reshape` (the same while somebody rides across it), `under` (bridges of every height, and whoever walks or swims against them), `networks` (traffic on roads drawn at random; with `melbourne` a yardstick), `over` (one road over another with traffic and people on both, `over 1 10` for ten minutes at each crossing, and roads with heights of their own), `sums` (digests of random maps, with the last word `copy` of Melbourne: two versions of the program have to print the same), `shapekeys` (the keys for that), `taking` (what stands on a copy of Melbourne is taken away, cut and painted, and comes back), `blocks` (blocks are added, erased and painted there: by chance, with keys and clicks, by several people, and how long it takes), `parts` (pieces of buildings are copied, moved, turned, repeated and kept there, also from damaged files), `land` (the same with pieces of land; and every kind of step as a line of text, which has to give the same map file), `blend` (how two paints meet: the cells, the file, the layers of the picture and the keys), `repair` (floating blocks and holes are found, and what stands is not), `trees` (the trees of that map are moved, copied, made larger and taken away, by chance, by several people and with keys), `homes` (its ordinary houses are changed and new ones put down, in the same ways), `streets` (its streets are taken over while traffic and trams go on, and the decks of its bridges are changed under feet and wheels), `water` (lakes, falls, fords and puddles: the cells, the file, the keys, the picture and a second computer), `ambient` (effects, birds, people, cars and sounds that a level puts somewhere), `decals` (what sticks to walls, floors and ceilings: files, letters, the keys, and that no text is mirrored) and `props` (everything in the streets is drawn, solid and selected where it stands). `town` needs four programs at once and is part of `tests/net.sh`. With `LOOK=<folder>`, `ambient`, `blend`, `blocks`, `decals`, `dome`, `editor`, `fronts`, `homes`, `houses`, `land`, `lock`, `mixed`, `over`, `own`, `parts`, `props`, `repair`, `shapekeys`, `streets`, `taking`, `texture`, `trees` and `water` save pictures of what they see there. The last word `fresh` plays a scene on a new, nearly empty map, for example `play 1 60 fresh`, the last word `copy` on a copy of Melbourne, and `MAP=<file>.map` on the map in that file.

`sizes` draws every page of the menus in six sizes and three shapes of window, with keys and with fingers, and looks whether every row and the end of every page can be reached. It also tries the title in a fourth shape, the highlight under the mouse, the map and the stick with fingers, the page where the controls are moved, and the saved menu size. With `NET_SHOT=<name>` it saves pictures. Run it when you change a menu.

`tests/run.sh` takes one to three minutes, depending on the build. `tests/compare.sh` takes under two minutes, or just the time of two builds when the programs are identical. On a Mac all scenes start at once; `MOST=6 tests/run.sh asan` plays no more than six at a time, which `asan` needs on most computers, as 82 of them together want far more memory than there is.

Only one of `tests/run.sh`, `tests/net.sh` and `tests/compare.sh` runs at a time on a computer, in all worktrees together: the network tests run in real time, and fail if something else keeps the processor busy. A second one says that it is waiting, and starts by itself. On Windows nothing waits: run one at a time yourself.

### Without a Mac, and on GitHub

`tests/units.sh` checks `core`, `city`, `snapshot` and `net` alone, with clang on Linux, Windows (Git Bash) or a Mac: maths and chance, damaged and lost packets, sockets, the tape of the replay, the roads of both cities, and damaged level and map files. It uses the address and undefined-behaviour sanitizers; `tests/units.sh release` does without. A single part runs with, for example, `cd tests && build/units-asan net 2`; the number is the seed. The parts `maps`, `shaping` and `solids` are the same tests as the scenes of those names. A new test that needs nothing above these layers belongs into one of the `tests/units_*.inc` files, or into a file of its own that `tests/units.cpp` includes.

[`.github/workflows/tests.yml`](.github/workflows/tests.yml) runs after every push, for pull requests from forks, and by hand from the *Actions* page, all of it on Linux:

| Job | What |
| --- | --- |
| Layers and units | `ownership.py`, `layers.py`, `headers.sh`, `join.py`, `units.sh asan` |
| The playable game compiles | `gridlock.cpp` with SDL 3, as somebody on Linux would build it |
| Scenes 1 to 6 | A sixth each of the scenes of `tests/run.sh release --draw-every=1500 --draw-size=quarter --steady`, chosen with `PART=1/6`, which spreads the long ones evenly |

- When a job fails, its logs are at the bottom of the page of that run, under *Artifacts*.
- `--steady` loads the city in a fixed order, so a scene goes the same way every time and a failure there can be repeated: run the same scene with the same options. Without it, as in a run of your own, every run is a little different; that finds more, but a bot can get stuck by chance.
- `NO_NET=1` leaves out the network tests there: they run in real time and need about eight cores. **Run them yourself** after changing the network or what other players see.
- Nothing there runs on a Mac: neither Cocoa, Core Audio and Core Text, nor the graphics driver of Apple. `tests/compare.sh`, `asan` and `tsan` for the whole game, Windows and Android are not run there either.

On Windows the harness creates each temporary test directory exclusively, with a unique name, so reused process IDs and files left by a failed run cannot contaminate another fixture. The layer-unit script locates the sanitizer DLLs itself.

Full race scenarios (`race` with more than 1,000 seconds) allow every race its 600-second limit, joining attempts and the steps between races; they stop once all cases finish. Short race runs keep the requested duration. The overlapping-road fixture postpones ambient getaway chases so gunfire cannot masquerade as a road-geometry failure. Decal pixel checks wait for both tile workers and the near/far mesh fade. Network comparisons use the recorded host-loading delays for discrete state as well as positions; their numerical tolerances are unchanged.

The `across` fixture waits for rebuilt tile solids before aiming at newly added or raised blocks, including with reduced drawing.
Melbourne quest checks give each quest round the former scene allowance, with a watchdog for each round, so retries of an earlier quest cannot
starve later quests. They still require every quest to finish twice.

### Comparing two versions

`tests/compare.sh` compares your working copy with the last commit; `tests/compare.sh <commit>` compares it with any other. It builds both, plays the same eight scenes in each (skating and walking, driving, police chases and all jobs, in both cities), and compares fingerprints twice a second.

- Treat every difference as real, in the **world**, the **sound** or the **picture**. The time printed is where to start looking.
- The scenes repeat exactly because the harness loads the city with a single thread while it records. With several threads, tiles join the world in the order they happen to finish, which slightly changes sounds and pictures. It also waits for the thread that works out the route line on the radar. If you add work on another thread that can be seen or heard, make the harness wait for it too. `harness race` always runs this way, so a race that fails can be repeated with the same seed and the same build (`release` and `asan` race differently); the other checks of `tests/run.sh` keep several threads and differ a little from run to run. The shaders have a part in it too: a derivative inside a branch gives a few pixels that differ from run to run, on Apple silicon at least (see the rules in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md#rules-to-keep-when-changing-things)). If only pictures differ, play the same program twice: when those differ as well, look for that first. Versions before this was put right differ from themselves in up to a quarter of the pictures, so a comparison with one of them says something about world and sound only.
- After a deliberate change everything later in that scene differs too, so a comparison cannot tell you whether anything *else* changed. That is why structure and behaviour go in separate commits.
- Compare only builds made on the same machine.

### What the tests cannot tell you

- They run about 87% of the lines, but do not judge whether the game looks right or is fun.
- The job bot takes shortcuts: it appears at its destination and skips stages that need skill. "Finished" means the job can run to its end, not that a player can complete it.
- `sizes` draws the menus and presses their entries, but cannot tell whether they look right. The real window, keyboard and sound device are not covered at all. Play the game after changing those, in both builds if you changed `src/platform/`.
- `Game::sane` repairs impossible positions before the tests can see them.

## Debugging

Somebody shows you an odd spot with a snapshot (**F12** in the game)? `harness spot <text file> <picture.png>` looks at it again, with the same map and level. [`.claude/skills/snapshot/SKILL.md`](.claude/skills/snapshot/SKILL.md) says how to read the text and where to look in the code. Claude Code uses it by itself when such a text is pasted.

**Your own saved game.** A build from here reads and writes the same save as the game you play. Before you start one, copy the folder:

```sh
cp -R ~/Library/"Application Support"/"GRIDLOCK 02" ~/Desktop/gridlock-save-backup
```

The harness never touches the save.

**When a test fails**

1. Read its log. `tests/run.sh` names it: `tests/build/<build>-<number>.log`, or `tests/build/net-<build>/` for the network tests.
2. Run that scene alone, with the words from the failure line. The build must be the same:

   ```sh
   tests/build/harness-asan chase 4 90
   ```

3. If it does not fail again, add `TRACE=/tmp/trace.txt` in front. The city is then loaded by one thread, and every repeat with the same program and seed is the same. This does not work for `audio`. Races always run this way.
4. Try a few other seeds, and the same scene in the version before your change. Bots sometimes get stuck by chance.
5. If only network tests fail, look at what else the computer is doing (`uptime`), and repeat them alone: `tests/net.sh release`. A `release` run notices by itself when hardly any processor core was idle: it says `computer too busy` and plays everything once more. Twice too busy counts as failed, although it says nothing about the game. The tests themselves need about eight cores, so a small computer may always say so. There `NET_BUSY_OK=1 tests/net.sh release` compares all the same: a pass counts, a failure may still be the computer. Say in your report that you used it.

**With a debugger.** Build the harness without optimisation. This takes about 20 seconds:

```sh
mkdir -p tests/build
clang++ -std=c++17 -O0 -g tests/harness.cpp -o tests/build/harness-debug \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
lldb -- tests/build/harness-debug play 1 60
```

`Game::sane` runs in every tick and quietly removes cars and people with impossible positions, or puts the player back. When something vanishes or jumps, set a breakpoint on the lines there that do the repair, not on the function. A build without optimisation rounds differently, so it does not play exactly like the others.

**Settings of the harness,** given as environment variables:

| Name | Effect |
| --- | --- |
| `TRACE=file` | Writes a fingerprint of world, sound and picture twice a second |
| `NET_LOG=file` | `host` and `guest` write down what they have or see, for `tests/net_compare.py` |
| `NET_SHOT=start-of-name` | Pictures of what guests see, as `.bmp` files. `tests/net.sh` always leaves one, of the light at a job's goal: `tests/build/net-<build>/together-goal.bmp` |
| `NET_LOSS=.05`, `NET_DELAY=.1` | Loses that share of the packets, and delays all by so many seconds each way |

The top of `tests/harness.cpp` lists all scenes.

## Commits

1. **One kind of change per commit:** moving code, restructuring, or changing behaviour.
2. Say in the message what was checked, for example "The compiled program is identical".
3. Do not commit `gridlock`, `build/` or `tests/build/`; git already ignores them.

## Splitting work between people or agents

This worked well for splitting the sections:

- Give each worker **its own files**. Two workers never edit the same file.
- Give each a git worktree of their own, from `main`.
- **Only one full test run at a time on a computer.** The network tests run in real time and fail when others take the processor.
- Give everyone the same exact check, and have them report its result.
- Only one person commits, after running the check again on the combined result.

It suits mechanical work on separate files. Most of the remaining restructuring crosses many files, so do those tasks one at a time.
