# Multiplayer: what to do next

Written on 2026-12-24, for a session that starts without any history. It covers what is open after free roam, shared jobs, races, pickups and paint shops. How everything works is in [MULTIPLAYER.md](MULTIPLAYER.md); read that first, then [CONTRIBUTING.md](../CONTRIBUTING.md).

## Start here

- **Branch from `main`.** `multiplayer` was merged into it on 2026-12-24. `restructure` is older and lacks all of the network. Nothing has been pushed; do not push.
- **This is a personal project for now.** Nothing gets published, so no licence file is needed yet.
- **Another session is active** in the worktree `cross-platform-library-options-edd64b`. It started at `0b00e57`, so it lacks pickups and paint shops. On 2026-12-24 it had uncommitted changes in `gridlock.cpp`, `src/08_audio.inc`, `src/08_audio/11` and `13`, `src/24_game.inc`, `tests/headers.sh`, `tests/layers.py` and several guides, plus a new `src/platform/`. Leave its folder and its programs alone. Whoever merges second resolves the conflicts, most likely in `24_game.inc`.
- **Two Macs have played together.** That was the version before pickups and paint shops. `a63b95f` has only been tested on one Mac.

### Decided by the user

Do not ask about these again:

- Home network first. One player's game is the host, and the session ends when they quit. Up to eight players.
- Everybody brings and keeps their own money and weapons.
- Shared jobs: one at a time, by invitation, everybody in it is paid. Races are free for all, paid by position.
- **A shared job that begins with one player is a solo job. A shared job that everybody but one has dropped out of becomes a solo job.** Solo jobs do not keep others from starting a shared job, or solo jobs of their own.
- Guests buying and keeping cars (Murray's, the garage) comes later: it is not part of this plan.
- Work goes into `main` as soon as it is finished and passes all checks.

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
| **C** | Solo jobs beside a shared one, and personal jobs | Large | | `17_places.inc`, `18_missions/` |
| **D** | Chat | Small | | `22a_session/`, `20_hud.inc`, `24_game.inc` |
| **E** | Play on two Macs and judge the delay | By hand | | none |
| **F** | Less delay for guests | Medium to large | E says it is needed | `net/04`, `22a_session/04`, `24_game.inc` |
| **G** | Loose ends of shared jobs | Small to medium | C | `18_missions/` |
| **H** | Housekeeping | Very small | | `.gitignore` |

### What can run in parallel

```
first    A1  (lock for the network tests; very small)
            |
wave 1   A2-A4     B     C1 -> C2 -> C3     D     E (the user)     H
                               |            |
wave 2                   C4  C5  C6         F, if E asks for it
                               |
wave 3                   C7, then G
```

- **A, B, C and D can run at the same time,** each in its own worktree and branch. Their main files do not overlap.
- **C1 to C3 run one after another,** because each rebuilds what the next one stands on. C4, C5 and C6 can then run side by side: three different functions, although in the same file, `08_side_work.inc`.
- **D and F must not overlap:** both change the guest's side and `24_game.inc`.
- **Expected small conflicts:** `NET_VERSION` (keep one number above both), the list of scenes in `tests/run.sh`, the end of `tests/harness.cpp`, and the checklists in `MULTIPLAYER.md`. Put each new test into a file of its own, `tests/<name>_test.inc`, and add it to the files that `tests/compare.sh` copies.
- **Merge order:** B, D, A, C. The small ones first, so that the long one takes them in once. C1, C2 and C3 may each go into `main` on their own. Run the full checks after every merge, not only before.
- **Full test runs must not coincide.** The network tests run in real time, and the suite already keeps every processor core busy. That is what A1 is for. Two to three tracks at once is a sensible limit on one Mac.

## A. Dependable network tests

**Problem.** `tests/net.sh` compares positions with fixed limits. When something else uses the processor, the Melbourne run (5% loss, 0.1 s delay) fails. It failed several times on 2026-12-24 while another session ran its tests, and once with the previous version on a quieter computer. A test that fails by chance gets ignored.

1. **A1. One run at a time. Done:** `tests/lock.sh`, taken by `run.sh`, `net.sh` and `compare.sh`. The system holds the lock, so none can be left behind.
2. **A2. Tell a slow computer from a wrong picture. Done.** Let host and guests log how long their pictures took. If pictures came too late, `net_compare.py` says "computer too busy" and the run is repeated once. It must not count as passed.
3. **A3. The jump in position. Done.** The test itself moves guests about, and now and then a comparison across such a move gives an error of hundreds of metres. Log the moves and leave those moments out.
4. **A4. Cover what has not been tried over the network. Done:** a whole race and a whole shared job with two guests; a paint job by a guest; and a picture of a guest's screen that shows a job's goal light. Guests did not see these lights until `a63b95f`, and nobody has looked at one since.

**Done.** Why `net menu` failed once is not proven; it has not come back. **Done when** ten runs in a row pass on a quiet Mac, a run on a busy Mac says so, and a deliberately wrong position is still noticed.

## B. Birds and debris

**Done.** `Life::shareBirds` and `awayFromSeats`; `harness around` tries both. Nobody has watched it on a screen yet.

**Problem.** Both still follow the host only.

- `Debris::step` in `09_crash/03_wreckage.inc` removes everything farther than 190 m from `gSeat`, which is the host at that point. Wreckage beside a distant guest disappears at once. `Debris::add` picks the piece to give up in the same way.
- `09_crash/05_car_driving.inc:192` drops small parts only within 90 m of the same player.
- `Life::nestAt` is one place (`11_street_life/12_pigeons.inc`), so the 20 birds gather around one player.

**Do:** use `fromSeats(p)` for the three distances. It is the distance along the ground, so check that one player still gets the identical result; if not, write a version that measures in space. For birds, either move the flock to a player who has none nearby and cannot see it leave, or share the 20 among groups of players. `BIRD_N` is part of the snapshot and the recorder; raising it costs more than it gives.

**Done when** a test crashes a car beside a player 1 km from the host and finds the pieces there after five seconds, and each of two distant players has birds within a minute.

## C. Solo jobs and personal jobs

**Problem.** The city can run one job, because its state is a single set of variables in `Missions`: `cur`, `st`, `t`, `num`, `car`, `act`, `drv`, `race`, `scene`, `call`, `after`, `crew`, `boss` and more. So whoever does a job alone blocks everybody, and with more than one player `Missions::idle` offers no skate spots and no shifts (`alone` in `18_missions/09_offers_and_tick.inc:68`).

**Goal.** Several jobs at once: at most one shared, and any number of solo ones, one for each player.

**Rules.** The first three are decided, the others are suggestions that can be built unless the user objects:

1. If the countdown ends and only one player is in, the job is solo from the start.
2. If only one of several is left, because the others were killed, arrested or have left the city, the job goes on as a solo job. Its stage, cars and timer stay as they are. This holds for races too.
3. In both cases somebody else can propose a shared job at once.
4. A solo job never turns back into a shared one.
5. The same job cannot run twice at a time: its cars and people stand in fixed places. It is not offered while somebody does it.
6. Whoever accepts an invitation gives up his solo job or shift, and is told so before he accepts. What a shift has earned stays his.
7. Only those in a job see its goal, timer and lights (`beacons.who`).
8. Story jobs count in the host's saved game, whoever does them, as today.

**Steps:**

1. **C1. Dips for each player. Done.** `Places::dip` has a single `dipT`, and a second request is silently dropped while one is running. With several jobs that can skip a step of a script. Move it into `Visitor`. Small.
2. **C2. Take `Missions` apart, without any change in behaviour. Done:** `missions.job` is the one `Job`. What belongs to one job goes into a `struct Job`, with the scripts as its members, since they use these fields everywhere and capture `this`. What belongs to the city stays: story progress, belongings, the people who offer jobs (`host`), the invitation. There is still exactly one `Job`. `compare.sh` must report `same`. This is the largest step; do it in several commits.
3. **C3. Several jobs. Done.** A list of them, each run in its own crew's turn, and rules 1 to 6. Things that jobs share today and that need an answer for several:

   | What | Now | With several jobs |
   | --- | --- | --- |
   | `traffic.ease`, `traffic.thin` | One value set by the job | `thin` is by player already; do the same for `ease`, or take the emptiest |
   | `trams.power` | Off during one Melbourne quest | Off while anybody does that quest |
   | `police.marked`, `hunt[].cap`, `.grip` | Set for the crew, or for everybody | Per player, by the job that he is in |
   | `places.freebie` | A bit for each player | Clear only the bits of that crew |
   | People and cars of the story | 24 slots (`ST_CAST`), 12 cars for each job | Raise the number and `NET_VERSION`, and measure what it costs |
   | The talking scene and its camera | The first player's | Only with a single player in the city, as today |
   | `T` for "try again" | One failed job | One for each player |

4. **C4. Skate spots. Done** (`Job::tricks`). The simplest: no cars and no people.
5. **C5. Taxi. Done** (`Job::taxi`). Passengers for several drivers at once.
6. **C6. Police shifts. Done** (`Job::vigil`). A suspect's car for each officer. Suspects must not count as the wanted player of `Police::hunt`. Watch `vehicleSlots()`.
7. **C7. What a guest takes home. Done.** Beaten skate spots belong to each player: send `beaten` along in `HelloS` and back in `SelfS`, as with tapes, and never take away what a guest already had. Cars are not part of this.

All eight rules are built. Nobody has played any of it in a real window yet.

Street races and The Pit are offered to everybody already. Rules 1 and 2 are all that changes for them.

**Done when:**

- A new scene has six players: one starts a job that nobody joins; two others then start a shared job; one of these two is killed, and the other finishes it alone; meanwhile a third shared job can be proposed; one drives a taxi and one skates. Everybody is paid for their own work only.
- `harness crew`, `race` and `jobs .. 4` still pass, and `compare.sh` reports `same`.
- A guest's skate spots are in his saved game afterwards.

## D. Chat

**Done:** Y opens a line. Nobody has tried it in a real window yet.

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

1. **Done.** With several players nearly all jobs are open in a new game. What is done before its turn pays a quarter and does not count in the story. People and cars of a job no longer vanish or glide in view.
2. Go through the scripts: what can the others do while the boss does the work? The scripts have been read; the user has not decided on these four changes yet:
   - Block Party and Council Approved: the tricks of everybody count.
   - Zoom Zoom and Flat White, Run: the next stop is shown as well.
   - Lost Property: anyone in the job can find a tourist.
   - The Bickie Bandit: boxing in counts for everybody.

## H. Housekeeping

Done: `.DS_Store` is ignored.

## Not in this plan

- **Cars for guests:** Murray's Motors, the own car at the barricade, Lorraine's list. Decided: later.
- **A licence.** To be settled only if the project is ever published: the code comes from `OminousIndustries/gridlock-02`, and the Melbourne map from somebody else's Minecraft world.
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
2. Start B, C and D or A2 to A4, each in a worktree of its own from `main`. Give each one its section above plus "Start here".
3. Merge in the order given, with full checks after each.
4. The user's questions are answered: see "Decided by the user". Tell them which of the suggested rules in C were built.
5. Bring the checklists in `MULTIPLAYER.md` up to date as things are done, and delete this file at the end.
