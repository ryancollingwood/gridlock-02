# GRIDLOCK '02: instructions for agents

An open-world game in C++17, about 75,000 lines, compiled as a single file. This page is the short version for anybody, person or agent, who changes it. [CONTRIBUTING.md](CONTRIBUTING.md) has the details.

## Before you start

- Branch from `main`. Work in a git worktree of your own if others are working at the same time: `git worktree list` shows them. Leave their folders, branches and running programs alone.
- Do not push, publish or open a pull request unless the owner asks for it.
- Read "Rules to keep when changing things" in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). For anything about several players, read [docs/MULTIPLAYER.md](docs/MULTIPLAYER.md) too.

## Build and run on a Mac

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock --city newyork
```

- There is no build system. For SDL and other systems see [CONTRIBUTING.md](CONTRIBUTING.md#build).
- **A build of yours plays the owner's real saved game,** in `~/Library/Application Support/GRIDLOCK 02`. Copy that folder before you start the game. The tests never touch it.
- The game opens a window and plays sound. To check something without either, use the harness in `tests/`.

## Rules that are easy to break

- **Order matters.** A part can use only what is included before it. Some `.inc` files are pieces of one struct, so an editor may show errors in them that are not there: trust the compiler.
- **Layers.** A file uses only its own layer and those below it. `tests/layers.py` checks this.
- **Owners.** Everybody may read `gSeat->hero`; only `Hero`, `Police` and `Player` change it. `tests/ownership.py` checks this.
- **Do not split a formula into steps.** That changes the rounding, and then the game no longer plays exactly as before.
- **Several players.** `gSeat` is the player whose turn it is, not "the player". Do not assume that there is only one, or that the city is New York.
- **Network.** Whatever arrives is untrusted: give every new field its limits in `pass`. Raise `NET_VERSION` when anything that is sent changes.
- **Style.** Two spaces, lines of up to 160 columns, and comments that say why.

## Check your change

| You changed | Run |
| --- | --- |
| Structure, not behaviour | `tests/compare.sh` must say `same` everywhere, or that the programs are identical; then `tests/run.sh asan` |
| Behaviour | `tests/run.sh` and `tests/run.sh asan`, then play the part you changed |
| Threads, tile loading, sound hand-over | `tests/run.sh tsan` as well |
| The network, or what other players see | `tests/run.sh asan`, then `tests/run.sh`. Both end with the network tests |
| `core`, `city`, `snapshot` or `net` | `tests/units.sh` as well. It takes a minute or two and needs no Mac |
| Only the guides | Nothing to run. Check the links |

- **One full test run at a time on a computer,** counting those of other worktrees. The network tests run in real time and fail when something else needs the processor.
- `tests/compare.sh` cannot say `same` between a version before 94e0a85 and one after it on Apple silicon: since then every step of a formula is rounded as written.
- `tests/compare.sh` compares with the last commit, so run it before you commit, or name an older commit.
- The tests do not cover the real window, keyboard and sound device, and cannot tell whether the menus look right. Say so in your report if you changed those and nobody has played it.
- A test has failed? See [Debugging](CONTRIBUTING.md#debugging).

## Commit

- One kind of change in each commit: moving, restructuring, or behaviour.
- Say in the message what was checked. Report failures and skipped checks as they are.
- Update the guide that describes what you changed.
