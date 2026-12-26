# Merging Windows, Melbourne's buildings, Android and the level editor

Everything comes together on the branch `merge/android-and-level-editor`, made from local `main` (e80a274). No other branch is changed. It goes into `main` through a pull request.

**State:** steps 1 to 4 are done. What is left is the list at the end.

## What there is to merge

| Branch | Tip | Where it is already |
| --- | --- | --- |
| `windows-port` | 95219ee | In `main` and in the Android branch: nothing to do |
| `claude/serene-cannon-f2jvge` (shop fronts, Melbourne's buildings, traffic) | f40a873 | In the Android branch: comes with it |
| `claude/android-compilation-readiness-d2c5ee` | 94e0a85 | Nowhere: first merge |
| `level-editor-plan` | 6267322 | Nowhere: second merge |

So there are two merges, not four. Do not merge `serene-cannon` alone: its test `looks` needs the rounding of 94e0a85, which only the Android branch has.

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

On a Mac `run.sh` starts all scenes at once. With those of the merged version, `asan` used over 40 GB of swap here and took very long, so run fewer at a time.

Results at 73add54, on a Mac, with 5 to 12 scenes at a time:

| Check | Result |
| --- | --- |
| `release`, 78 scenes and the network tests | all `ok` |
| `asan`, 78 scenes and the network tests | all `ok`; the network tests five more times, all `ok` |
| `tsan`, 23 scenes and the network tests | all `ok` |
| Builds with Cocoa, SDL, and SDL with plain lettering | no message |
| `tests/compare.sh 8ca12d9`, the state after step 1 | `same` in all eight scenes |

### What is still open

- `closed 10 0 0 melbourne` and, on some runs, seeds 23 and 35 fail "elsewhere traffic goes on". Queues form, and `refill()` then lets fewer cars come on purpose. The same happens in some streets without any wall. The seeds in `run.sh` pass.
- `closed 2 0 0 fresh` fails: a car appears 114 m away, from behind the corner of a house. See `CLOSED_STREETS_RETEST.md`.
- `closed 2` (New York) fails with `asan` alone, and did so before the traffic fixes. Nobody has looked for the cause.
- M1 to M3 in `FINDINGS.md`. M1 matters for play between a Mac and a Windows computer.

## Before it goes into `main`

- [ ] Build on Windows and start it. Nobody has since 95219ee.
- [ ] Build for Android and start it on a phone. The merged branch builds cleanly and passes `tests/android.py` in the Android 15 emulator (`-gpu host -feature GuestAngle`); a real phone has not been tried yet.
- [ ] Play it on a Mac in a real window, the editor too. Copy the saved games first.
- [ ] Look whether `main` or `level-editor-plan` has moved since e80a274 and 6267322.

Then merge the pull request with a merge commit. Do not squash it: the fixes are separate commits so that each can be taken back alone.
