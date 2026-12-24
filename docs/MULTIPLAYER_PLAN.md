# Multiplayer: what to do next

Written on 2026-12-24, for a session that starts without any history. It covers what is open after free roam, shared jobs, races, pickups and paint shops. How everything works is in [MULTIPLAYER.md](MULTIPLAYER.md); read that first, then [CONTRIBUTING.md](../CONTRIBUTING.md).

## Start here

- **Branch from `multiplayer`** (this file is on it), not from `main` or `restructure`. Those lack all of the network. Nothing has been pushed; do not push unless asked.
- **Another session is active** in the worktree `cross-platform-library-options-edd64b`. It started at `0b00e57`, so it lacks pickups and paint shops. On 2026-12-24 it had uncommitted changes in `gridlock.cpp`, `src/08_audio.inc`, `src/08_audio/11` and `13`, `src/24_game.inc`, `tests/headers.sh`, `tests/layers.py` and several guides, plus a new `src/platform/`. Leave its folder and its programs alone. Whoever merges second resolves the conflicts, most likely in `24_game.inc`.
- **Two Macs have played together.** That was the version before pickups and paint shops. `a63b95f` has only been tested on one Mac.

### Decided by the user

Do not ask about these again:

- Home network first. One player's game is the host, and the session ends when they quit. Up to eight players.
- Everybody brings and keeps their own money and weapons.
- Shared jobs: one at a time, by invitation, everybody in it is paid. Races are free for all, paid by position.
- Personal jobs come after that. This plan is where they come.

### Rules that hold for every task

- With one player the game stays identical: `tests/compare.sh` reports `same` everywhere. Move whole formulas; splitting one changes the rounding.
- What arrives from the network is not trusted. Every new field gets its limits in `pass(io, x)`, and every new message a sample in `testRubbish`.
- Every change of what is sent raises `NET_VERSION`. All players then need the new build.
- One small change per commit.

## Overview

| Track | What | Size | Needs | Main files |
| --- | --- | --- | --- | --- |
| **A** | Make the network tests dependable, and cover more | Medium | | `tests/` |
| **B** | Birds and debris around every player | Small | | `09_crash/03`, `09_crash/05`, `11_street_life/12` |
| **C** | Personal jobs | Large | | `17_places.inc`, `18_missions/` |
| **D** | Chat | Small | | `22a_session/`, `20_hud.inc`, `24_game.inc` |
| **E** | Play on two Macs and judge the delay | By hand | | none |
| **F** | Less delay for guests | Medium to large | E says it is needed | `net/04`, `22a_session/04`, `24_game.inc` |
| **G** | Loose ends of shared jobs | Medium | C, and answers from the user | `18_missions/` |
| **H** | Housekeeping | Small | Answers from the user | `.gitignore`, licence |

### What can run in parallel

```
first    A1  (lock for the network tests; very small)
            |
wave 1   A2-A4     B     C1 -> C2 -> C3 -> C4 -> C5     D     E (the user)     H
                         |                                    |
wave 2                   G                                    F, if E asks for it
```

- **A, B, C and D can run at the same time,** each in its own worktree and branch. Their main files do not overlap.
- **C1 to C5 run one after another.** They share `Missions` and mostly the same file.
- **D and F must not overlap:** both change the guest's side and `24_game.inc`.
- **Expected small conflicts:** `NET_VERSION` (keep one number above both), the list of scenes in `tests/run.sh`, the end of `tests/harness.cpp`, and the checklists in `MULTIPLAYER.md`. Put each new test into a file of its own, `tests/<name>_test.inc`, and add it to the files that `tests/compare.sh` copies.
- **Merge order:** B, D, A, C. The small ones first, so that the long one takes them in once. Run the full checks after every merge, not only before.
- **Full test runs must not coincide.** The network tests run in real time, and the suite already keeps every processor core busy. That is what A1 is for. Two to three tracks at once is a sensible limit on one Mac.

## A. Dependable network tests

**Problem.** `tests/net.sh` compares positions with fixed limits. When something else uses the processor, the Melbourne run (5% loss, 0.1 s delay) fails. It failed several times on 2026-12-24 while another session ran its tests, and once with the previous version on a quieter computer. A test that fails by chance gets ignored.

1. **A1. One run at a time.** A lock shared by all worktrees, for instance a folder in `$TMPDIR` made with `mkdir`, taken by `tests/run.sh` and `tests/net.sh`. `run.sh` calls `net.sh`, which must not wait for itself. A lock left by a program that no longer exists is removed. Do this first and merge it at once.
2. **A2. Tell a slow computer from a wrong picture.** Let host and guests log how long their pictures took. If pictures came too late, `net_compare.py` says "computer too busy" and the run is repeated once. It must not count as passed.
3. **A3. The jump in position.** The test itself moves guests about, and now and then a comparison across such a move gives an error of hundreds of metres. Log the moves and leave those moments out.
4. **A4. Cover what has not been tried over the network:** a whole race and a whole shared job with two guests; a paint job by a guest; and a picture of a guest's screen that shows a job's goal light. Guests did not see these lights until `a63b95f`, and nobody has looked at one since.

**Done when** ten runs in a row pass on a quiet Mac, a run on a busy Mac says so, and a deliberately wrong position is still noticed.

## B. Birds and debris

**Problem.** Both still follow the host only.

- `Debris::step` in `09_crash/03_wreckage.inc` removes everything farther than 190 m from `gSeat`, which is the host at that point. Wreckage beside a distant guest disappears at once. `Debris::add` picks the piece to give up in the same way.
- `09_crash/05_car_driving.inc:192` drops small parts only within 90 m of the same player.
- `Life::nestAt` is one place (`11_street_life/12_pigeons.inc`), so the 20 birds gather around one player.

**Do:** use `fromSeats(p)` for the three distances. It is the distance along the ground, so check that one player still gets the identical result; if not, write a version that measures in space. For birds, either move the flock to a player who has none nearby and cannot see it leave, or share the 20 among groups of players. `BIRD_N` is part of the snapshot and the recorder; raising it costs more than it gives.

**Done when** a test crashes a car beside a player 1 km from the host and finds the pieces there after five seconds, and each of two distant players has birds within a minute.

## C. Personal jobs

**Problem.** With more than one player, `Missions::idle` offers none of these (`alone` in `18_missions/09_offers_and_tick.inc:68`). The reason is that a job in progress is a single set of variables in `Missions`: `cur`, `st`, `t`, `num`, `car`, `act`, `drv`, `streak`.

**Goal.** Any player can work a shift or try a skate spot while others do something else, including a shared job.

**Suggested rules,** unless the user says otherwise:

- Personal and shared jobs do not block each other. Whoever accepts an invitation ends their own shift and keeps what they have earned.
- Only the player concerned sees the goal, the timer and the lights (`beacons.who`).
- Whoever is killed or arrested ends their own shift only.

**Steps, in this order:**

1. **C1. Foundation.** First give each player their own dip to black: `Places::dip` has a single `dipT`, and a second player's request is silently dropped while one is running. When Lorraine takes a car, that would leave the car standing there. Then move the state of side work into a `Shift`, one for each seat, and run it in that player's turn. No behaviour changes for one player.
2. **C2. Skate spots** (`Missions::tricks`). The simplest: no cars and no people. It proves the foundation.
3. **C3. Taxi** (`Missions::taxi`). Needs passengers for several drivers at once. Drawn people of the story have 24 slots (`ST_CAST`), and a static check guards their number.
4. **C4. Police shifts** (`Missions::vigil`). Needs a suspect's car for each officer. Suspects must not count as the wanted player of `Police::hunt`. Watch `vehicleSlots()`.
5. **C5. Own belongings.** Buying cars from Murray, the own car at the barricade and Lorraine's list know only the host (`idle`, `home`, `yard`). Send a guest's `owns`, `bought`, `wanted` and `beaten` along in `HelloS`, and back in `SelfS` or a message of its own. Never take away what a guest already had: `SelfS::give` does this for tapes. Decide with the user whether Murray's cars are in this step or later.

Street races and The Pit need nothing here: they are already offered to everybody, and one player can ride them alone.

**Done when** a new scene has six players in which two drive taxis, one is on a police shift, one skates and two do a shared job, all at once; everybody is paid only for their own work; and a guest's progress is in his saved game afterwards.

## D. Chat

A key opens a line of text, Enter sends it, Esc closes it. Messages show for some seconds with the sender's name in their colour (`MAN_COL`).

- While typing, letters must not steer. `Front::typing()` and the key handler in `24_game.inc` do this for the menu; extend that. The keys the player holds down must be let go when the line opens.
- Two messages: one from guest to host, one from host to everybody. The host adds the sender; a guest cannot name one.
- Limits: 100 characters, plain letters only (`plainName` and `Reader::text` show how), and at most a few messages in ten seconds from each guest. Until now a guest sends a single kind of message, `MSG_HELLO`; `Host::hear` ignores all others.
- `24_game.inc` is also being changed by the cross-platform session: keep the addition there small.

**Done when** `tests/net.sh` passes messages in both directions, damaged and excessive ones do no harm, and typing "wasd" does not move anybody.

## E. Two Macs, 30 minutes (the user)

Both need the same build of `a63b95f` or later: `tests/build/gridlock-m1.zip`. Change roles halfway, because only guests feel the delay.

| Try as a guest | Look for |
| --- | --- |
| Drive fast through traffic for five minutes | Does steering feel late? Do cars jump? |
| Walk, skate and do some tricks | The same, and whether tricks come off as they do alone |
| Join a race and a shared job | Can you see the lights at the gates and goals? |
| Take a pickup, buy at the stall, have a car painted | Does it work, and does the other player see it? |
| Let the host quit | Do you get your title page back, and is your money still there? |

Notes on what felt wrong decide whether F is needed. This can happen at any time beside the other tracks.

## F. Less delay, only if E asks for it

In this order, stopping as soon as it feels right:

1. **Measure.** Show the delay on the screen in a test build: network, `Clock::back`, and how old the shown picture is. On one Mac a guest was 40 to 90 ms behind the newest report.
2. **Show less late.** Tune `Clock` in `net/04_stream.inc`. The cost is more visible jumps on bad Wi-Fi.
3. **Predict walking and skating.** The guest runs `Player::step` and `Skater::step` for himself on the loaded city, and is corrected smoothly by the host's reports. This breaks the rule that a guest runs no rules, so it needs a clear border.
4. **Cars last.** Their soft bodies are hard to predict. Perhaps only the camera and the steering wheel should react at once.

**Done when** the user says it feels right, and `net_compare.py` still agrees with the host.

## G. Loose ends of shared jobs

1. A shared job that somebody does alone, because nobody joined, still keeps everybody else from starting one. **Question for the user:** may others join later, or may somebody else's job replace it? Making it a personal job would mean one copy of every script's state for each player, which is far more work.
2. In a new game only the block party is offered, because the other jobs of the story need it. With several players there should be more to do at once.
3. Go through the scripts: what can the others do while the boss does the work?

## H. Housekeeping

- `.DS_Store` is not ignored; two such files lie in this worktree.
- The licence is the Unlicense, by the user's word, but there is no licence file. **Ask first:** the code comes from `OminousIndustries/gridlock-02`, and the Melbourne map from somebody else's Minecraft world. What may be licensed is for the user to settle before anything is published.
- `multiplayer` is not merged into `main`. **Ask** when the user wants that.

## Not in this plan

- **Windows and Linux:** the cross-platform session.
- **Contests for tricks and stunts,** and **players against each other:** milestones 5 and 6 in [MULTIPLAYER.md](MULTIPLAYER.md). Personal jobs make the first of them easier.
- **Play over the internet.** There is no password and no encryption, so an open city is safe only among people you trust in the same network.

## Checks

```bash
tests/run.sh
```

```bash
tests/run.sh asan
```

```bash
tests/run.sh tsan
```

```bash
tests/compare.sh
```

`run.sh` ends with the network tests. Before each commit: the first and the last. Before each merge: all four. When a driving or race test fails, run it with several seeds and against the previous version before blaming the change: the order in which streets finish loading differs a little from run to run.

## For whoever coordinates

1. Do A1 yourself and merge it.
2. Start B, C and D or A2 to A4, each in a worktree of its own from `multiplayer`. Give each one its section above plus "Start here".
3. Merge in the order given, with full checks after each.
4. Ask the user the questions in C5, G and H together, not one at a time.
5. Bring the checklists in `MULTIPLAYER.md` up to date as things are done, and delete this file at the end.
