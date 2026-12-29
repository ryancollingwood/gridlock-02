# Review findings

Reviewed 2026-12-23 at commit `145bb97`, on an Apple silicon Mac. See [ARCHITECTURE.md](ARCHITECTURE.md) for how the code is organised. Updated the same day after the source was split into `src/`; file names below are relative to that folder.

## Verdict

No reproducible gameplay, memory or threading bug was found. The main risks are about maintenance: upstream may still work from source parts that are not in this repository.

## Open items

### Repository

| ID | Priority | Finding | Suggested action |
| --- | --- | --- | --- |
| R1 | High | **Upstream's `gridlock.cpp` appears to be generated from parts that are not here.** Comments named `50c_hands.inc`, `50h_far.inc`, `53_police.inc`, `64_police.inc`, `73_traffic.inc`, `73a_drivers.inc`, `73b_trafficdraw.inc`, `83_progress.inc` and others. **Partly resolved:** the file is now split here, and the comments name the new files. Upstream may still have its own layout. | Ask upstream for the parts before starting stage 2 of the [plan](REARCHITECTURE.md). |
| R2 | Medium | **The licence is not written down in the repository.** The repository owner says it is the Unlicense (2026-12-23). On that date neither this checkout nor `OminousIndustries/gridlock-02` on GitHub had a licence file. | **Done:** upstream has added `LICENSE`, the Unlicense, and it is merged. It does not cover the Melbourne map, which comes from somebody else's Minecraft world. |
| R3 | Low | **The game is only partly tested by itself.** A headless harness was added in `tests/` after this review; upstream's own harness is not included. `.github/workflows/tests.yml` now plays the scenes of `tests/run.sh` on Linux after every push, but not the network tests, the sanitizers for the whole game, or anything on a Mac. | Run `tests/run.sh` and `tests/run.sh asan` before committing, on a Mac if you changed what is drawn or `src/platform/`. |
| R4 | Low | **The built `gridlock` binary (6.7 MB) is untracked and there is no `.gitignore`**, so it was easy to commit by accident. | **Done:** `.gitignore` added. |

### Code

| ID | Priority | Finding | Suggested action |
| --- | --- | --- | --- |
| C1 | Medium | **OpenGL is deprecated on macOS.** It works today (reported as `4.1 Metal`), but the whole renderer depends on it. | Nothing now. Keep it in mind for long-term plans. |
| C2 | Low | **`fov` can be used uninitialised** in `Missions::film` (`18_missions/06_offers_and_scenes.inc`). `best` starts at -1 and any valid ray result beats it, so this needs a NaN position. | **Done:** it starts at `.6f`. |
| C3 | Low | **Startup failures are only printed to stderr.** A shader error or missing OpenGL 4.1 calls `exit(1)`, so someone who double-clicked the program sees it vanish. | Show an alert. |
| C4 | Low | **`gTime` is a 32-bit float.** After about 36 hours in one session its resolution (1/64 s) is coarser than a tick (1/120 s). `tick` keeps a `double` clock, so time still runs at the right speed. One simulated minute starting at 140,000 s showed no fault. | None needed unless very long sessions matter. |
| C5 | Low | **Only one damaged save is kept.** Each new `save.bad.txt` replaces the last. | Add a timestamp if recovery matters. |
| C6 | Low | **Unused code.** `hills`, `easy`, `Police::bribe`, `Police::dismiss`, `Police::hunted` and two empty `if` bodies were removed; the bribe pickup keeps its own code. Still unused: `Life::hire` (`11_street_life/09_injuries_and_carjackings.inc`) and the "puppet" mode it starts, for people steered by the police or a job. | Keep it if new jobs may use it; otherwise remove the whole mode together. |
| C7 | Low | **Some functions are very long.** The job `switch` (`18_missions/07_job_scripts.inc`) is over 1,000 lines, and `Renderer::render` (`02_render/14_frame.inc`) is about 370. | Split only when working on them. |

### After the merge of Android and the level editor

Added 2026-12-25, from reviews of the merged code.

| ID | Priority | Finding | Suggested action |
| --- | --- | --- | --- |
| M1 | Medium | **Mac and Windows build slightly different cities.** Where one call has two random draws among its arguments, C++ leaves open which comes first. On Mac and Android clang draws from left to right, for Windows from right to left. So the trees and rubbish bags of New York (`city/05_kerbs.inc`, lines 166 and 169) stand elsewhere on Windows, or are of another kind. What is drawn after them is the same again. A search finds about a hundred such calls in `src`, many of them only paint. Host and guest on different systems are not told: `worldSum` looks at lanes and parked cars, not at props. | Partly fixed: street kerbs, ordinary buildings and everyday pedestrian choices now draw in the macOS order; protocol 24 rejects older layouts. The existing New York building baseline passes on Windows. Audit the remaining painted textures, effects and park props in the same way. |
| M2 | Low | **Any guest can wipe the undo history of a map.** `WANT_LAND` asks the host for the whole map, and `Host::whole` then tells everybody to forget what can be taken back. The host answers it before he looks whether the guest may build, at most once in five seconds for each guest. | At least refuse it more often to guests who may only watch. |
| M3 | Low | **A copy of Melbourne is not quite Melbourne.** Its car-free streets are known by name and only there, and its lanes behind the houses are not dressed: `Traffic::carFree`, `Kit::cityStyle`. | Let a map say which of its roads have no cars, and work out lanes from the houses of the map. Both change the map file. |

### Behaviour worth knowing

These follow from the design and may be intended.

- Broken street props come back once their tile has unloaded and reloaded; the broken state lives only in the loaded tile.
- Below 20 fps the game runs in slow motion.
- Teleports and scene cuts load tiles on the main thread. The longest pause seen was about 63 ms. Without teleports the slowest update was 9 ms.

## What was checked

| Check | Result |
| --- | --- |
| README build command | Builds with no warnings |
| Existing `gridlock` binary against a fresh build | Same machine code |
| `-Wall -Wextra -Wshadow -Wconditional-uninitialized` | 119 shadowing warnings and C2 |
| Clang static analyzer | 11 warnings: 8 dead stores, 3 false positives (below) |
| Address and undefined-behaviour sanitizers | Clean: 60 s of random play, plus 125 s that started all 12 jobs |
| Thread sanitizer | Clean: 20 s of random play, plus 30 s with the radio and mixer on their own threads |
| Random play, optimised build | Two 400 s runs and several shorter ones: no crash, NaN position or invalid audio |
| Save parser | 20,000 corrupted inputs: always stable and in range |
| Save recovery on disk | Good, truncated, garbage and unwritable cases all handled as designed |
| Average update time | About 0.2 to 0.3 ms per 60 fps frame, excluding drawing |

Times are simulated seconds. "Random play" means random key presses, with teleports around the map in most runs.

### Security

- No networking, and no launching of other programs.
- The only files written are in the save folder. The save file is the only input read from disk; it is limited to 256 KB and its values are clamped.
- `dlsym` is used only to look up three system keyboard-layout functions.

### Analyzer warnings judged false

- `09_crash/04_impulses.inc`, null `b`: `h.level` is set only for contacts between two cars, so `b` exists.
- `09_crash/10_bike_rails_and_walls.inc`, uninitialised rail index: `findRail` returns true only after filling in its result.
- `14a_police_actions/02_fighting.inc`, uninitialised `net`: it is a reference to `life.net`, captured by a lambda.

### Repeating the runtime checks

```sh
tests/run.sh         # optimised build, one to two minutes
tests/run.sh asan    # memory and undefined behaviour
tests/run.sh tsan    # threads
```

These now go further than the review did: they also drive every kind of vehicle, run from the police at every wanted level, and take all twelve jobs to their end. The memory, undefined-behaviour and thread sanitizers are clean on these scenes too (the thread run covers random play, a chase and audio). The scenes run about 87% of the lines, against 70% for random play and the save checks alone. The harness was checked against three planted bugs (a save value out of range, a buffer that was too small, a job that did not start) and caught each one; the buffer needed `asan`.

It has two blind spots. `Game::sane` repairs NaN positions within the tick, so the harness will not report them. It also checks for errors, not for correct pictures or gameplay. `tests/compare.sh` does notice when pictures, sound or gameplay change between two versions.

## What was not checked

- **Most of the file was not read line by line.** Read closely: saves, game loop, window, tile streaming, replay recorder, and audio threading. The rest was covered by searches, analysis tools and random play.
- No job was played to completion by a person. The job bot added later runs all twelve to the end, but skips the stages that need skill.
- The real window, full screen, mouse capture and audio device were not exercised.
- Drawing speed on the GPU was not measured.
- Intel Macs were not tested, although the code has Intel-specific paths.
