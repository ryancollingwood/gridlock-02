# Retest: cars that appear or vanish beside a closed street

Written on 2026-12-25. **Not done yet: put off by the owner.** It belongs to step 9 of [LEVEL_EDITOR_PLAN.md](LEVEL_EDITOR_PLAN.md).

## Purpose

When a level closes a street, no car may appear or vanish where the player looks. In one run that rule was broken twice. The retest is to find out whether the game does something wrong or the scene judges wrongly, and then to put right whichever it is.

## What happened

`tests/run.sh asan` at `8e4d263` played all scenes side by side. One failed, `closed 2 0 0 melbourne`:

| Street | Message |
|---|---|
| City Rd, two directions, 109 m | 0.2 s: one has appeared 93 m away |
| Russell St, watched, 97 m | 40.6 s: one has vanished 66 m away |

The memory checker itself had no complaint. The street emptied and filled again as it should.

- Run alone afterwards, the same program passed three times, with the same numbers each time.
- The release build passed the scene in the full run at `d2c3c04`. The game is the same in `8e4d263`.
- The numbers of cars in the failed run differ from those of the runs alone. So the traffic took another course when the computer was busy.

## Seen since

On 2026-12-26, while other faults of closed streets were put right, on a computer that was only partly busy:

- Melbourne: seeds 2 to 36, and seeds 2 to 9 with the memory checker. New York: seeds 1 to 12. Nobody appeared or vanished where he looks. This does not replace the runs below: at most four ran at once.
- A new map: seed 2 (`closed 2 0 0 fresh`) fails every time: one appears 114 m away, 46.2 s after the street was closed. No wall and no tile has to do with it. The car is put behind the corner of a house, where `seen` says no, and comes into view with its first step of 6 cm. `Traffic::put` asks about the middle of the car alone, with a level and without one. It is not changed, as that would change the traffic everywhere.

## What may be the cause

Neither is proven.

1. **The car that appeared:** the tile with the wall is built again by a worker after the wall is taken away. On a busy computer that takes longer. Until then the old wall hides what is behind it, so a car may rightly be put there. If the tile is exchanged later in the same picture, the scene sees the car without the wall. The scene allows for this only in the first 4 pictures (`f > 3` in `ClosedTest::run`), and 0.2 s is about 12 pictures. This fits well.
2. **The car that vanished:** there is no good explanation yet. No wall changes at 40.6 s. To look at: a tram that hides the car for one tick, a car that rolls behind a corner within one picture, and a tile that arrives just then. From reading the code, `leave()` and `leaving()` look whether he is seen before they remove anybody. The end of a lane without a next one (`05_driving.inc`, `if (a.plan[1] < 0)`) removes him without looking.

## How to do it

1. Work in a copy of the repository, not in the branch.
2. In `src/16_traffic/*.inc`, print a line before every `drop(a)`: file and line, `a.gen`, `a.p`, `seen(a.p)`, `a.wait` and `a.slow`.
3. In `World::upload` (`src/05_world/48_world_streaming.inc`), print the borders of the tile where it becomes `Tile::LIVE`.
4. In `tests/closed_test.inc`, add the number of the car (`q.first`) and its place to the two messages "one has vanished" and "one has appeared".
5. Build the harness with the flags that `tests/run.sh asan` uses.
6. Wait until no other test run uses the computer. Then start eight to twelve `closed 2 0 0 melbourne` at once, each with a log of its own, so that the processor is as busy as in the full run. Repeat until one fails.
7. Find the number of the car in that log. For one that vanished, the line of `drop` says which rule removed him and whether he was seen. For one that appeared, see which tile became live just before.

## What to do with the result

| Found | Then |
|---|---|
| `seen 1` when he was removed | A fault in the game: that rule has to look first |
| `seen 0`, and a tile became live in the same picture | The scene is too strict: it should not count a car in the picture in which a tile is exchanged |
| `seen 0`, and a tram or a corner hid him for a moment | The scene is too strict: it should only count a car that was in view for several ticks |
| It never fails again | Say so here, with the number of runs. Do not loosen the scene without a cause |

**Done when** the cause of both messages is known, and after the change twelve runs at once and `tests/run.sh asan` pass. A change to the scene must not hide a real fault: with a `drop` put in on purpose for a car in full view, it still has to fail.
