# Working on GRIDLOCK '02

You need a Mac with Apple's Command Line Tools (`xcode-select --install`), and Python 3 for `tools/join.py`.

| Read | For |
| --- | --- |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | How the game works, where things are, and rules that are easy to break |
| [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md) | Tasks ready to pick up, with a definition of done for each |
| [docs/REARCHITECTURE.md](docs/REARCHITECTURE.md) | Why the code is being restructured, and how far that should go |
| [docs/FINDINGS.md](docs/FINDINGS.md) | Known problems, and what has and has not been checked |

## Build

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

A full build takes about 8 seconds, so there is no build system.

### With SDL 3 instead of Cocoa

Window, keys, mouse and sound can also go through [SDL 3](https://libsdl.org), as a first step towards other systems. It still needs a Mac, because lettering does. With SDL installed (`brew install sdl3 pkgconf`):

```sh
clang++ -std=c++17 -O2 -DGRIDLOCK_SDL gridlock.cpp -o gridlock-sdl \
  $(pkg-config --cflags --libs sdl3) -framework OpenGL \
  -framework CoreText -framework CoreGraphics -framework CoreFoundation
```

## How the source is laid out

`gridlock.cpp` includes three layer headers and then the sections in `src/`, in order. A letter, as in `14a_police_actions`, marks a section taken out of the numbered one before it; the numbers match the headings in the code. A large section is a list of includes for the parts in its folder, each with a remark saying what is in it. To find something, read those lists or search `src/`.

- **It is all one compilation.** A part can use only what is included before it. Code that needs something later is declared early and defined later; for example, `Police` is declared in `src/12_police.inc` and its functions are in `src/14a_police_actions/`.
- **Some parts are pieces of one struct**, marked `inside struct …`. They do not make sense alone, and editors may show false errors in them.
- **Section files that list parts contain only includes.** Put code and comments in the parts.
- To add a part, create the file and add its include line where it belongs. `tools/join.py` joins everything into one file and stops with an error if an included part is missing.

- **`core.h`, `city.h` and `snapshot.h` come first** and stand on their own. The comment at the top of each lists what it offers. A new part there may use only what the header includes; `tests/headers.sh` checks it.
- **`platform.h` is what the game asks of the system** for window, keys, mouse and sound. `src/platform/mac.inc` and `src/platform/sdl.inc` each do all of it; a change to `src/platform/interface.inc` needs both, so build both. `src/platform/apple_info.inc` holds the name macOS shows for either. Put no game rules there.
- **There are two cities.** `gCity` says which one is loaded and `melbourne()` tests for it. It is set before `game.init()` and never changes while the game runs; flying to the other city starts the program again. Changes for Melbourne must leave New York as it was: `tests/compare.sh` plays New York only and must say `same`. What the buildings of a city may have stands in its own table, `src/05_world/13c_city_styles.inc` for New York and `src/05_world/46b_melbourne_houses.inc` for Melbourne: put a new part into the table of the city it belongs to and leave its share in the other at nothing. The scene `looks` of `tests/run.sh` compares all ordinary buildings of New York with `tests/looks_new_york.txt` and names the blocks that changed. If you meant to change them, run `build/harness-release looks write` in `tests/` and commit the new file along with the change.

## Which check to run

| You changed | Run | Expect |
| --- | --- | --- |
| Only comments, or where code lives | `tests/compare.sh` | `the compiled programs are identical` |
| Structure, but not behaviour | `tests/compare.sh`, then `tests/run.sh asan` | World, sound and picture `same` in every scene |
| Behaviour, on purpose | `tests/run.sh` and `tests/run.sh asan`, then play the part you changed | All `ok` |
| Threads, tile loading or audio hand-over | `tests/run.sh tsan` as well | All `ok` |
| Anything that other players see, or the network | `tests/run.sh asan`, which ends with `tests/net.sh asan`; then `tests/net.sh release` | All `ok` |

Every `tests/run.sh` begins with three quick checks. `tests/headers.sh` fails if a layer header no longer compiles alone. `tests/layers.py` fails if a file uses something from a layer above its own; a new section needs an entry at the top of that script. `tests/ownership.py` fails if code outside `Hero`, `Police` and `Player` changes the player's state directly, or if gameplay draws or uses the recorder, the replay or a camera. The top of that file says what to use instead.

`tests/run.sh` takes one to three minutes, depending on the build. `tests/compare.sh` takes under two minutes, or just the time of two builds when the programs are identical.

### Comparing two versions

`tests/compare.sh` compares your working copy with the last commit; `tests/compare.sh <commit>` compares it with any other. It builds both, plays the same four scenes in each (skating and walking, driving, police chases, all twelve jobs), and compares fingerprints twice a second.

- Treat every difference as real, in the **world**, the **sound** or the **picture**. The time printed is where to start looking.
- The scenes repeat exactly because the harness loads the city with a single thread while it records. With several threads, tiles join the world in the order they happen to finish, which slightly changes sounds and pictures. It also waits for the thread that works out the route line on the radar. If you add work on another thread that can be seen or heard, make the harness wait for it too. `harness race` always runs this way, so a race that fails can be repeated with the same seed and the same build (`release` and `asan` race differently); the other checks of `tests/run.sh` keep several threads and differ a little from run to run. Rarely, a single picture of the jobs scene still differs for an unknown reason: it has happened three times, in different versions, and could not be made to happen again in 8, 108 and 28 repeats. If a single picture differs while world and sound are the same, run the comparison again before looking for a fault.
- After a deliberate change everything later in that scene differs too, so a comparison cannot tell you whether anything *else* changed. That is why structure and behaviour go in separate commits.
- Compare only builds made on the same machine.

### What the tests cannot tell you

- They run about 87% of the lines, but do not judge whether the game looks right or is fun.
- The job bot takes shortcuts: it appears at its destination and skips stages that need skill. "Finished" means the job can run to its end, not that a player can complete it.
- Menus are barely covered (about 20%), and the real window, keyboard and sound device are not covered at all. Play the game after changing those, in both builds if you changed `src/platform/`.
- `Game::sane` repairs impossible positions before the tests can see them.

## Commits

1. **One kind of change per commit:** moving code, restructuring, or changing behaviour.
2. Say in the message what was checked, for example "The compiled program is identical".
3. Do not commit `gridlock`, `build/` or `tests/build/`; git already ignores them.

## Splitting work between people or agents

This worked well for splitting the sections:

- Give each worker **its own files**. Two workers never edit the same file.
- Give everyone the same exact check, and have them report its result.
- Only one person commits, after running the check again on the combined result.

It suits mechanical work on separate files. Most of the remaining restructuring crosses many files, so do those tasks one at a time.
