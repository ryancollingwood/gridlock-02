# Merging Windows, Melbourne's buildings, Android and the level editor

Everything comes together on the branch `merge/android-and-level-editor`, made from local `main` (e80a274). No other branch is changed. It goes into `main` through a pull request: https://github.com/ryancollingwood/gridlock-02/pull/4. With `gh`, say `-R ryancollingwood/gridlock-02`; without it, number 4 is one of the original repository.

**State:** steps 1 to 5 are done. What is left is the list at the end.

## What there is to merge

| Branch | Tip | Where it is already |
| --- | --- | --- |
| `windows-port` | 95219ee | In `main` and in the Android branch: nothing to do |
| `claude/serene-cannon-f2jvge` (shop fronts, Melbourne's buildings, traffic) | f40a873 | In the Android branch: comes with it |
| `claude/android-compilation-readiness-d2c5ee` | 94e0a85 | Nowhere: first merge |
| `level-editor-plan` | 6267322 | Nowhere: second merge |
| `windows-deps-and-test-guards` | 5e53f26 | Nowhere: third merge, see step 5 |
| Android test hook, a commit on `merge/android-and-level-editor` itself | fab9d12 | Here already, see step 5 |

So the first four need two merges, not four. Do not merge `serene-cannon` alone: its test `looks` needs the rounding of 94e0a85, which only the Android branch has.

## Step 1: Android

Four files conflict. One more does not compile, and git does not say so.

| File | What to do |
| --- | --- |
| `CONTRIBUTING.md` | The Android text, with main's sentence on `compare.sh` |
| `src/23_front.inc` | The word `HERE` from Android, the question `missions.jobOf(*gSeat)` from main |
| `tests/harness.cpp` | Android's way to notice a wedged racer, main's way to clear the jam; both lists of scenes |
| `tests/layers.py` | Both new sections |
| `src/23a_touch.inc` | No conflict, but `missions.talking()` must be `missions.job.talking()` |

The network version goes up to 6: rounding, traffic and lots differ from version 5.

Check: all scenes `ok`. `tests/compare.sh` cannot say `same` against the old `main`, because formulas are now rounded as written and traffic and shops change on purpose. Compare with the Android tip instead.

## Step 2: the level editor

Twelve files conflict, but the larger part is a port that git does not ask for. Both sides had rewritten how Melbourne's houses are made: one computes them once, the other changes them while the game runs. Work in this order:

1. **City layer.** `melLot`, `melPodium` and the skins of walls go into `src/city/04a_melbourne_lots.inc`. Shops are dealt in `Houses::in`, and again when a level changes a house. Otherwise the table of signs is read past its end.
2. **Which city is it?** `cityStyle()`, `facadeParam` and the shader must ask the same question, `cellLand()` or `cityDef().look`. If they do not, maps of one's own get garbled windows.
3. **Melbourne's houses, lanes and towers** (46b, 46c, 46d) draw the lot they are given, not entry number n of a table.
4. **Traffic.** Keep both sets of rules, written with `keepLeft()`, `isCar()` and `isFixed()`.
5. **Menu.** LEVELS is left out on Android: the editor has no buttons for fingers.
6. The network version goes up to 10, above both sides. `46c_level_pieces.inc` becomes `46f_level_pieces.inc`.

Check: `tests/compare.sh` against the result of step 1 must say `same` in all eight scenes. `looks` and `houses` must pass in both cities. Never write `looks_new_york.txt` anew to make it pass.

## Step 3: faults

Each fault gets a commit of its own after the merges, so that it can be read and taken back alone. A traffic fix is judged over many seeds, not over the one that `tests/run.sh` plays.

## Step 4: tests

`tests/run.sh` with `release`, `asan` and `tsan`, on the finished branch, and builds with Cocoa, SDL and plain lettering.

On a Mac `run.sh` starts all scenes at once. With those of the merged version, `asan` used over 40 GB of swap here and took very long, so run fewer at a time: `MOST=6 tests/run.sh asan`.

Results at 73add54, on a Mac, with 5 to 12 scenes at a time. The pull request has those for 90fba3b, after the small faults were fixed: 80 scenes, all `ok` in the end.

| Check | Result |
| --- | --- |
| `release`, 78 scenes and the network tests | all `ok` |
| `asan`, 78 scenes and the network tests | all `ok`; the network tests five more times, all `ok` |
| `tsan`, 23 scenes and the network tests | all `ok` |
| Builds with Cocoa, SDL, and SDL with plain lettering | no message |
| `tests/compare.sh 8ca12d9`, the state after step 1 | `same` in all eight scenes |

Once more on 26 December 2026 on an M1 Max with 32 GB. The game is that of 90fba3b, with the tools of step 5 on top:

| Check | Result |
| --- | --- |
| `release`, 80 scenes, 8 at a time | all `ok` |
| `asan`, 80 scenes, 6 at a time, and the network tests | all `ok`, in 20 minutes |
| `tsan`, 23 scenes, 6 at a time, and the network tests | all `ok`, in 22 minutes |
| `tests/net.sh release` | all `ok` in the end. Three times before, the computer was too busy to say: Docker and the indexing of macOS took the processor |
| Builds with Cocoa, SDL, and SDL with plain lettering | no message |

And once more on the same day and the same Mac, with the larger menus, the map and the steering changed after the game had been tried on a phone:

| Check | Result |
| --- | --- |
| `release`, 82 scenes, 8 at a time | all `ok` |
| `asan`, 82 scenes, 6 at a time, and the network tests | all `ok` |
| `tests/net.sh release` | `ok` by itself afterwards. In the full run the computer was twice too busy to say |
| `tests/android.py` in the emulator | passes, with the new checks of menus, map and stick |
| `tsan` | not run again: nothing about threads was changed |

Then the touch stick was fixed in its place and the page for moving the touch controls was added (see [ANDROID.md](ANDROID.md#the-stick-the-menus-and-the-map)):

| Check | Result |
| --- | --- |
| `release`, 82 scenes, and the network tests | all `ok` |
| `asan`, 82 scenes, 6 at a time, and the network tests | all `ok` |
| `tests/android.py` in the emulator | passes; it now moves the stick and a button and finds both there after a restart |
| `tsan` | not run again: nothing about threads was changed |
| On a real phone, by hand | 2d26dd5 works on a Pixel 8 Pro |
| Steering the board with a real mouse, on a Mac | works in 2d26dd5 |

### What is still open

- `closed 10 0 0 melbourne` and, on some runs, seeds 23 and 35 (on 26 December: 35, not 23) fail "elsewhere traffic goes on". Queues form, and `refill()` then lets fewer cars come on purpose. The same happens in some streets without any wall. The seeds in `run.sh` pass.
- `closed 2 0 0 fresh` fails: a car appears 114 m away, from behind the corner of a house. See `CLOSED_STREETS_RETEST.md`.
- `closed 2` (New York) used to fail with `asan` alone. At 90fba3b it no longer does: 11 of 11 runs pass, eight of them at once, all with the same numbers. What cured it is not known.
- M1 to M3 in `FINDINGS.md`. M1 matters for play between a Mac and a Windows computer.

## Step 5: tools for Windows and Android

Both came on 26 December 2026, on top of 90fba3b. Neither changes the game: with both, the Mac game and the test harness compile to exactly the same programs as 90fba3b. So the Mac test results for 90fba3b still hold.

| What | What it brings | State |
| --- | --- | --- |
| Android, fab9d12 | `tests/android.py` plays the game in the emulator through a hook that only `-PtestHook=1` compiles in | In this branch |
| Windows, 7f3d3b0 to 5e53f26 | `tools/install-windows-deps.ps1`; a list of what Windows needs; tests that cannot run there now say so | Merged, without a conflict |

Checked on a Mac, on a trial merge of both: `layers.py`, `ownership.py`, `headers.sh` and `join.py` pass; the game compiles with Cocoa, with SDL, and with SDL and the hook; the checksum of SDL 3.4.22 is the one that its release page gives. When they were merged, neither the Android test nor the PowerShell script had been run here.

**Corrected after the merge:**

- `tests/android.py` took the first device that was attached and deleted the saved game on it. On a real device that has the game it now asks first.
- It read `files/log.txt` only at the end, though the game begins that file anew with every start. It now keeps the messages of every start.
- It refuses an app that was built without the hook, before it installs or deletes anything.
- `install-windows-deps.ps1` says when clang is installed but not on `PATH`, and what to do about it.
- `CONTRIBUTING.md` gives a command that Windows does not refuse.

**Corrected after a review on 26 December 2026:**

- `tests/android.py` was content with the state from before when it brought the game back from the background, so that check could not fail. Now it waits for new pictures. It also refuses to guess between several devices, changes nothing on a phone before its question, keeps the logs after a failure, and gives up when `adb` does not answer.
- `install-windows-deps.ps1` swallowed what `winget` says.
- `MOST` limits how many scenes `tests/run.sh` plays at once, also with the bash of macOS. `tests/compare.sh` no longer calls two programs identical that it cannot read. A `lockf` that does not work no longer makes the tests wait for ever. On Windows the tests take SDL 3.4.22 if several versions are there.

**Not tried yet:** the Android test with a phone; its refusals were tried with a made-up `adb`. The changed PowerShell script has not been run at all, and nobody has let it install anything: before the change it was run only where everything was there already.

**To look at when it is run on Windows,** found by reading and left alone, because it cannot be tried here:

- `winget` ends with -1978335189 when a package is there already and up to date. The script takes that for a failure and stops: for example when the Build Tools are there without the C++ part.
- If an install fails, the table and the advice about `PATH` are not printed.
- It says OK to the Build Tools without looking for a Windows SDK, and to those of 2017.
- Python from the Microsoft Store counts as missing.
- On old versions of Windows 10 the download of SDL may need TLS 1.2 to be switched on.

### Played in a real window on a Mac

On 26 December 2026, driven by a program that presses keys and clicks, with saved games of its own: title, New York and Melbourne, on the board, on foot and into a car, map, list of keys, pause. In LEVELS a level was begun, for which the game started itself anew; a ramp was put down, taken back and put down again, saved, stood on, and there again after the next start. Pictures and text were as they should be.

Keys could only be tapped, not held. So that program did not drive or skate any distance, listen to the sound, use full screen, look around with the mouse, or shape a map of one's own. The owner has since played 2d26dd5 there by hand for a while, and reports that it works.

## Before it goes into `main`

**Windows is untested.** On 26 December 2026 the owner chose to merge without waiting for it. The two open points below are to be done afterwards.

- [x] Merge `windows-deps-and-test-guards`.
- [ ] Run `tools/install-windows-deps.ps1` on Windows, with `-CheckOnly` first.
- [ ] Build on Windows and start it, and run `tests/run.sh` there. Nobody has reported that since 95219ee; the branch with the tools tried only the script and the guards.
- [x] Build for Android and try it in the emulator. Its author reports that it builds cleanly and passes `tests/android.py` in the Android 15 emulator (`-gpu host -feature GuestAngle`).
- [x] Run the changed `tests/android.py` in the emulator once more. It passes, also after the corrections of 26 December.
- [x] Start it on a real phone, by hand. The builds of f3a5e52 and 2d26dd5 (larger menus, touch controls that can be moved) ran on a Pixel 8 Pro on 26 December 2026.
- [x] Start it on a Mac in a real window, the editor too: see step 5.
- [x] Steer the board with a real mouse. It works on a Mac, in 2d26dd5.
- [x] Play it there by hand for a while: drive, skate, listen, full screen, shape a map. The owner reports that it works, in 2d26dd5.
- [x] Look once more, just before, whether `main` or `level-editor-plan` has moved. Everything on both is here: `main` on GitHub has nothing more, and `level-editor-plan` was last at 6267322; that branch is gone since.

Then merge the pull request with a merge commit. Do not squash it: the fixes are separate commits so that each can be taken back alone.
