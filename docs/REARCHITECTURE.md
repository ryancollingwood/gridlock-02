# Plan: restructuring GRIDLOCK '02

Status, 2026-12-23: **stages 0, 1 and 2 are done.** Stage 2 covered moving misplaced code, removing unused code, giving the player's state one owner, freeing gameplay from replays and cameras, separating simulation from drawing, giving the first three layers a header, and checking the dependencies automatically. The tasks are written out in [NEXT_STEPS.md](NEXT_STEPS.md). Measurements were made on commit `145bb97` unless noted. Background is in [ARCHITECTURE.md](ARCHITECTURE.md) and [FINDINGS.md](FINDINGS.md).

## Recommendation

Restructure in small, checkable steps, and do not rewrite. Do stages 0 to 2 and then stop and reassess. Stages 3 and 4 follow from the long-term goals below, but none of them is scheduled.

The aim is code that is easy to find your way around and safe to change. Faster builds and better performance are **not** reasons to do this: a full optimised compile takes about 8 seconds, and an average simulation update takes about 0.3 ms.

## What the measurements show

| Fact | What it means for the plan |
| --- | --- |
| Splitting at the 24 section headings gives **identical machine code** | The first split carried almost no risk |
| The simulation is **repeatable**: six runs of one seed gave the same state fingerprint at all 60 checkpoints, at both `-O1` and `-O2` | Every later step can be compared exactly with the version before it |
| The fingerprint notices a 0.001% change in gravity within two simulated seconds | It is sensitive enough to rely on |
| `hero` is used about 1,190 times in 15 of 24 sections, and was assigned directly 59 times outside the player's own parts | The player's state was the main tangle; those assignments have since been replaced |
| Missions, pickups and traffic used the recorder, the replay or the cameras directly; fixed in stage 2, task 4. The menus (`front`) are **not** used by lower layers; an earlier version of this table said so because it counted local variables of the same name | Some gameplay depends on presentation, but less than first thought |
| 42 `Police` methods sat in the player section | Some code was simply in the wrong place; it has since been moved |
| The world section is 23,000 lines, nearly a third of the file, almost all of it one struct (`Kit`, 22,301 lines) | It needs its own approach, below |

Usage counts come from a text search. Short names such as `R` and `W` are also used for local variables, so treat the counts as approximate.

## Long-term goals

Set by the repository owner on 2026-12-23. They were directions to keep open when this was written; multiplayer has since begun, see [`MULTIPLAYER.md`](MULTIPLAYER.md).

| Goal | What stands in the way today | What it changes in this plan |
| --- | --- | --- |
| New or different levels | Manhattan is built into the code: the street grid is constants and formulas, `Kit` has code for particular places, and jobs use fixed coordinates | In stage 2, keep city-specific data and code apart from the general map, streaming and building code |
| Multiplayer | There is one global `hero`, and police, traffic, crowd, missions and tile loading all assume a single player. Replays rewind the global clock | In stage 2, giving `hero` one owner matters more. Avoid adding new code that assumes one player. The later plan in [`MULTIPLAYER.md`](MULTIPLAYER.md) uses a seat for each player and does not need the `Sim` object |
| Windows and Linux | Window and input use Cocoa, sound output uses Core Audio, and signs and lettering use Core Text and Core Graphics with macOS fonts | Stage 3 becomes necessary. Put these behind a small `platform` layer. OpenGL 4.1 itself is available on both systems |

Two cautions:

- **Repeatable is not the same as identical everywhere.** Results matched across runs on one Mac. Different systems and compilers may round differently, so multiplayer should not rely on every machine computing the same result unless that is tested first.
- **All three goals move well away from upstream's single file**, so taking later upstream updates would become impractical.

The order that wastes least work would be other systems, then levels, then multiplayer, by far the largest. The owner chose to make multiplayer playable between Macs first, because it holds the most unknowns.

## Would Rust help with other systems?

**Recommendation: stay with C++ for the port.** The language is not what ties the game to macOS.

| Apple-specific code | Approximate lines | Replacement |
| --- | --- | --- |
| Drawing signs and lettering (Core Graphics, Core Text) | 200 | Windows: **done**, `src/platform/lettering_windows.inc`, with GDI+, DirectWrite and the fonts of Windows. For Linux PlutoVG looks suitable; not tried yet |
| Window, menus and input (Cocoa) | 500 | SDL 3: **done**, `src/platform/sdl.inc` |
| Sound output (Core Audio) | 40 | SDL 3: **done**, `src/platform/sdl.inc` |
| Sockets | 240, mostly the same on Linux | Windows: **done**, `src/net/00_winsock.inc`. Small changes for Linux |
| Files, home folder and random numbers | 14 | Windows: **done**, `src/platform/system.inc` |

These figures were corrected on 2026-12-24; the first estimate was about 320 lines in all. The Cocoa version stays the default, because it needs nothing installed. A Rust version would need the same replacements **and** a rewrite of the other 99%.

On a Mac the SDL version does not wait for the screen's beat: SDL 3.4.18 waits forever while the screen sleeps or is locked, which would stop a shared city. `Pacer` keeps time instead. The owner played both versions one after the other on 2026-12-24 and they felt the same.

The hardest item is lettering, in either language. About 430 calls draw text with ten macOS fonts such as Helvetica Neue and Marker Felt. They would need freely licensed substitutes, and signs would need checking by eye.

Other points against a rewrite:

- **The safety gain is small today.** The sanitizer runs found no memory or threading errors.
- **The design does not translate directly.** Rust discourages shared global state that anything can change, and that is how this game is built. Stage 2 would be needed first anyway.
- **Exact checking would be harder.** The C++ compiler merges some multiply-and-add steps on Apple silicon and Rust does not by default, so results would drift apart even if the translation were perfect.

Rust would be worth another look for a **separate multiplayer server**, where it would handle untrusted network input, or if you want to work in Rust for its own sake. After stage 2, single modules could also be replaced one at a time.

## Decide first: who owns the source?

The original comments show that upstream has this code in separate parts (`64_police.inc`, `73a_drivers.inc` and others). **Ask OminousIndustries about those parts before starting stage 2.** The licence is reported to be the Unlicense, which allows all of this; ask them to add the text to their repository so that it is on record (R2 in FINDINGS.md).

- **If they share them:** compare their layout with ours before going further.
- **If not, or if upstream is finished:** treat this repository as the source and carry on.
- **If you want to keep taking upstream updates to the single file:** do not go past stage 1. Later stages would make every update a manual merge.

## Target shape

Each layer may use only the layers above it in this table.

| Layer | Contents | Today's sections |
| --- | --- | --- |
| `core` | Maths, random numbers, input, time, events | `core.h` |
| `city` | Roads, blocks, terrain, collision, tile loading | `city.h`; the building of tiles is in 5 |
| `snapshot` | `Snap`, the recorder, and messages to the screen | `snapshot.h` |
| `sim` | Player, skating, vehicles, crashes, traffic, crowd, police, missions, pickups | 9 to 14, 16 to 18, parts of 6 and 7 |
| `present` | Renderer, city geometry, characters, HUD, map, audio, cameras, replay editing | 2, 3, 6, 8, 15, 18a, 19 to 21, most of 5 |
| `app` | Saves, menus, game loop, window | 22 to 24 |

The key rule is that **`sim` never calls the renderer, HUD or menus.** Drawing works mainly from `Snap` and has a section of its own (18a), and `gEvents` already carries messages. `gSeat->dash`, `snd` and `fx` can remain as one-way outboxes that the simulation writes to.

## Stages

Each stage leaves a working game and is a sensible place to stop.

### Stage 0: safety net (small) - done

1. Commit `docs/` and `tests/`, and add `/gridlock` to `.gitignore`.
2. Add the state fingerprint to `tests/harness.cpp`, with a mode that compares two builds. The prototype covered the player, vehicles, pedestrians and camera; add police, missions and money earned.
3. Lengthen coverage of driving, police chases and missions, where random play spends little time.

**Done when** a one-line physics change is reported as a difference and an untouched build is not.

**Result:** `tests/compare.sh` does this for the world, the sound and the pictures. A 0.001% change in gravity was reported; an untouched copy was not. The scenes run 87% of the lines, up from 70%: police went from 4% to 81% and missions from 11% to 63%.

### Stage 1: split into files (small, very low risk) - done

1. Cut the file at its section headings into `src/`, with `gridlock.cpp` reduced to a list of includes.
2. Cut `Kit` at its internal headings. A struct cannot span files on its own, so these begin as fragments included inside its body.
3. Add a script that joins everything back into one file, so the README's download-one-file promise still holds.
4. Correct the comments that name missing `.inc` files.

**Done when** the machine code matches the original exactly.

**Result:** 24 sections, eleven of them split further into 188 parts of at most 1,071 lines. The split joined back to the original byte for byte. After that, 15 comment lines were corrected, and the compiled program is still identical to one built from commit `145bb97`.

### Stage 2: untangle (large, moderate risk; the real benefit is here) - done

One change per commit. [NEXT_STEPS.md](NEXT_STEPS.md) has the details and a better-informed order; in outline:

1. **Move misplaced code.** Put the `Police` methods in the police file, and `Garage::draw` with the vehicle drawing. Remove the unused code listed in FINDINGS.md.
2. **Make headers honest.** Give each file a header listing what it offers, starting with `core`, then `city`, then `Snap`.
3. **Give `hero` one owner.** Replace the direct assignments elsewhere with named actions such as `player.heal(…)`, `player.disarm()` and `police.forgive()`. Reading stays direct.
4. **Remove upward dependencies.** Pass the few menu and replay settings that lower layers need as plain values.
5. **Separate simulating from drawing** where one struct does both, as in `Life`, `Police`, `Traffic` and `Player`.
6. **Separate collision from geometry in `Kit`** only if it turns out to be simple. They are generated together on purpose, so that walls match what is drawn.
7. **Add a script to the tests that fails on a forbidden dependency**, so the layers stay separate.

**Done when** the fingerprint is unchanged after each commit and the dependency check passes.

### Stage 3: separate compilation (medium; needed for other systems)

Turn the fragments into ordinary `.cpp` files, with shared globals declared `extern`, and add a CMake build.

- **For:** the compiler enforces the boundaries, and editors work better.
- **Against:** the build becomes more complicated for little speed gain. Take care with start-up order: globals are currently created and destroyed in file order, and that guarantee disappears across files.

### Stage 4: only when something needs it

| Change | Do it when |
| --- | --- |
| Put the globals in one `Sim` object | You want tests that reset cleanly, or several cities in one process |
| Break up the 1,000-line mission `switch` into one function per job | You are adding or changing jobs |
| Put a narrow interface in front of OpenGL, then write a Metal version | Apple announces removal of OpenGL. Windows and Linux do not need this |

## What to avoid

- **A rewrite.** Much of the value is in hand-tuned physics and animation numbers that would be hard to recover.
- **An entity-component system, scripting language or engine.** The limits here are 72 vehicles and 98 people; nothing measured calls for it.
- **Tidying and behaviour changes in the same commit.** The fingerprint is only useful if a difference always means a mistake.

## Risks

| Risk | Answer |
| --- | --- |
| The comparison covers 87% of the lines, and menus hardly at all | Play the game by hand after each group of changes |
| The job bot skips stages that need skill | Play a job by hand after changing it |
| Moving fields inside `Snap` breaks replays | `Recorder` already has a compile-time check on the order of its arrays |
| Upstream publishes a new version | Settle ownership first |
| Results could differ between Macs or compiler versions | Always compare two builds made on the same machine rather than storing one "correct" value |

## Suggested next step

Ask upstream about their source parts and future updates. Tasks 1 and 2 in [NEXT_STEPS.md](NEXT_STEPS.md) are small and a good way to try out the workflow.
