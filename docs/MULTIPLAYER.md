# Multiplayer

The plan for 8 or more people in one shared city: free roam first, then races and contests, fighting, and jobs together. Decided with the repository owner on 2026-12-23.

**Where it stands:** milestone 1 is done: everything that belongs to a player is in a `Seat`. Alone, the game plays as before. Melbourne is merged. Of milestone 2, up to eight players share one city inside one program (steps 1 to 3, without the police); steps 4 and 5 are open.

## Decisions

| Question | Decision |
| --- | --- |
| Connection | Home network first |
| Order | Playable between Macs, then the Windows and Linux port, then the other ways of playing |
| Host | One player's game runs the city; the session ends when they quit |
| Jobs | Global: one job at a time in the city. Everybody is asked, a countdown runs, and those who accept are teleported to where the job starts. All who joined are paid |
| Jobs and the police | Whoever is wanted has to lose the police before starting or joining a job |
| Personal jobs | Later |
| Next (2026-12-24) | 1. police for everybody, each with a wanted level of their own; 2. fuller streets; 3. global jobs |
| Progress | Everyone brings their own money and weapons, and keeps what they earn |

## What was measured

In the harness, on one Mac, 60 seconds each of `play`, `drive` and `chase`:

| What | Result | Meaning |
| --- | --- | --- |
| One picture's worth of rules (two ticks) | 0.23 to 0.40 ms on average, of 16.7 ms available | Several times more people and cars should fit. The worst single pictures took 35 to 42 ms and need watching |
| Changes in the world, 20 times a second, unpacked | 115 to 234 KB/s for one player's surroundings | About 2 MB/s from the host for 8 players, before packing |
| What drawing, HUD and sound read from the live rules instead of `Snap` | 43 different things, 74 uses | A guest has no live rules, so these must be sent |

## How it will work

**The host runs all the rules. Guests send their controls and draw what they receive.**

- No two computers have to calculate the same result. Shots, crashes and arrests are decided in one place.
- A guest's camera runs on the guest, so looking around is immediate. Moving takes one trip to the host and back; milestone 3 measures whether that is good enough. If not, predict walking and skating on the guest first. Cars come last, because their soft bodies are hard to predict.
- Host and guest are separate processes, so `cars`, `life`, `police` and `W` can stay global. One object for the whole simulation is not needed.

### Seats

`Seat` ([`08_seat.inc`](../src/snapshot/08_seat.inc)) holds what belongs to one person. `gSeat` points to the one whose turn it is.

- Code about *the player* uses `gSeat->hero`. The tick goes through the seats and sets `gSeat` for each (`Game::act`).
- Code about *the city* (traffic, crowd, police, parked cars, jobs) runs once and must say which seats it means: the nearest, any, or all. `seats()` are those with somebody in them; `nearestSeat(p)` and `fromSeats(p)` find the closest.
- With one seat the game must stay **identical**. `tests/compare.sh` checks that for every commit.

What a seat holds:

| Member | What |
| --- | --- |
| `hero`, `dash`, `viewer`, `keys`, `in`, `bikeKeys` | State, messages, viewpoint and keys, as values |
| `player`, `sk8`, `moments` | Pointers, because these types are defined later, with the rules. `Seated<Player> gPlayers(&Seat::player);` makes one for each seat |
| `no()`, `driver()`, `ped()` | The seat's number, and what vehicles and events call this player |

Rules for new code:

- **There are 8 seats, and `gTaken` of them are in use:** 1, until `Game::join(p)` lets somebody in. Never loop over `gSeats` itself.
- **Outside a tick `gSeat` is the player in front of this screen.** Camera, HUD and menus rely on it.
- **`Turn` hands the turn over for a block:** `{ const Turn turn(seatOf(c.driver)); ... }`. `bikeStep` uses it, so that tricks count for the rider.
- **Never compare a driver with a bare number.** Players are `DR_PLAYER + seat`. Ask `isPlayer(x)`, `isOther(x)` (somebody, but not a player) or `x == gSeat->driver()`. `>= 0` and `< 0` still ask whether there is anybody. `tests/ownership.py` checks this.
- **No `static` variables in functions** for anything that belongs to one player.

If another global has to move in: put it into `Seat`, add its name to [`tools/seats.py`](../tools/seats.py), run that, and break lines longer than 160 columns. The script changes names only, so no formula is split and rounding stays the same.

## Milestones

Each one leaves a working game.

### 1. Seats, still one player (large)

- [x] `Hero`, `Dash`, `Viewer`, `Keys`, `Input`, the keys for bike tricks
- [x] `Player`, `Skater`, `Moments`
- [x] Hidden state: the skater's `Rig`, the combo on a bike, the last safe place, how long since a car struck him
- [x] Which player: `DR_PLAYER` and `PED_HERO` are the first of a range

**Still about one player:** `Places` (the landlady, the paint shop, unique jumps), `Missions`, the snapshot, the cameras and the statistics in `Front`.

**Done when** all scenes compare as identical.

### 2. Several players in one process, without a network (large)

1. [x] A `party` scene in the harness (`harness party <seed> <seconds> <players>`): every second player drives about far away, the others press random keys close to the first.
2. [x] The city loads around everybody (`World::all`). Tiles that only others need are `bare`: solid, but not on the graphics chip.
3. Several seats at once:
   - [x] Traffic, trams, parked cars. One player who jumps elsewhere no longer resets the streets of the rest.
   - [x] Crowd. `Life` keeps a `Circle` for each player. Everybody deals with the nearest player; players who stand together share one crowd.
   - [x] `unseen()` and the other questions about sight ask everybody.
   - [x] Police. `Police::hunt` keeps what is known about each player: where he was last seen, the search, the reports. Every officer, car and helicopter has a `prey` and acts during that player's turn, so `gSeat` is the one he is after and `his()` what is known about him.
   - [ ] Places (pickups, paint shops, stalls), pigeons and debris still know only the first player.
4. Raise the limits (72 vehicles, 72 passers-by) in steps, measuring each time, and share them out fairly. The recorder and the 8 and 16 bit indexes must follow.
5. [x] Each player has their own wanted level. The whole city has 14 police cars for one player and two more for each other one, up to 28, and shares them among those who are wanted. There is one helicopter. `harness hunted <seed> <seconds> <players>` tries it.

**Measured on 2026-12-24,** eight players for ten simulated minutes, `-O2`:

| City | Average picture | 1 in 1,000 longer than | Worst | Cars around a driver | People around a driver |
| --- | --- | --- | --- | --- | --- |
| New York | 0.49 ms | 5.2 ms | 18 ms | 20 to 23 | 10 to 16 |
| Melbourne | 0.58 ms | 2.8 ms | 225 ms | 50 to 55 | 13 to 17 |

The average is far below the aim of 5 ms, so there is room for step 4: New York spreads its 560 drivers thinly over eight places. The 225 ms picture has not been looked into. It may be a player who wakes up in hospital, because the game then waits for the tiles there; that would stop everybody. These times leave out drawing, and the jumps that the test itself makes.

**For now nobody can take a car that another player sits in.** Whether that is allowed belongs to milestone 6.

**Done when** 8 spread-out bots run for 10 simulated minutes without sanitizer errors. Aim: under 5 ms on average per picture on the host, and none above 16 ms once loading is over.

### 3. Free roam between Macs (large)

1. **Complete the snapshot** with what drawing reads live: all players, pickups, parked and distant cars, clothes. Each guest also gets a private part: HUD, camera values, hints. Sounds and effects travel as messages.
2. **Test it without a network:** draw one picture from the live game and one from only the packed data, and compare.
3. **`src/net/`, a new layer** that uses only `core` and `snapshot`:
   - Snapshots by UDP, as differences from the last one confirmed, only for what is near, 30 to 60 times a second. A lost one is not repeated.
   - Joining, chat and one-time events by TCP.
   - Fixed sizes and byte order. The greeting holds the version and the city, so games that do not match refuse each other.
   - Every received value is checked before use.
4. **Menu:** host, join (games found on the network, or a typed address), player name, names above heads, players on radar and map.
5. **Shared clock:** pausing only opens the menu; replays and sleeping are off at first. Weather and time come from the host.
6. **Leaving:** the car stays, the player disappears, and earnings are saved on their own computer every few seconds.

**Done when** two Macs play for 30 minutes, and guests survive 5% lost packets and 100 ms delay in the test. **Then stop and play**, before the port and the other modes.

### 4. Windows and Linux (large)

Stage 3 of [the restructuring plan](REARCHITECTURE.md), then a small `platform` layer (window, input, sound output, files, sockets) using SDL, then lettering with a font library and free fonts.

**Done when** a Mac, a Windows and a Linux computer share one city.

### 5. Races and contests (medium)

Reuse the race code in `18_missions/02` and `05`: anyone opens a race, others join at the start line. Trick and stunt contests use the existing scores. Adds a shared table of results.

### 6. Against each other (medium)

- Player hits player with fists, guns and cars. A host setting turns it off.
- The host judges a shot by where the target was on the shooter's screen, within a small limit.
- Cops against robbers: some players spawn as officers and use the existing arrest rules.

### 7. Jobs together (large)

- `Missions` gets a list of members. "The player is there" becomes *any* or *all* members, stage by stage.
- `07_job_scripts.inc` is reviewed job by job, one commit each.
- Dialogue and goals go to members only. A job fails when all of them are dead or arrested.

## Tests

| When | What |
| --- | --- |
| Every commit | `tests/run.sh`, and `tests/compare.sh` identical for one player |
| Milestones 1 and 2 | Also `asan` and `tsan`, and `party` with a time limit |
| Milestone 3 | A new `tests/net.sh`: one host and several guests on one Mac, with delay and loss. Guests must see the host's positions, money and wanted levels. Random packets are fed to both |
| By hand | One player after each milestone; two Macs after milestone 3; all three systems after milestone 4 |

## Risks

| Risk | Answer |
| --- | --- |
| Driving feels delayed | Measure in milestone 3. Send more often, then predict on the guest |
| 8 people in 8 places share 72 cars | Raise and measure in milestone 2, before any network code |
| Loading tiles for 8 places makes the host stutter | Worker threads already build them; spread the uploads over several pictures |
| Harmful data from the network | Check sizes and ranges; feed random packets under the memory checker |
| Cheating | Not addressed: players trust each other. Play over the internet would need another look |

## Two cities

Melbourne was merged into the `multiplayer` branch on 2026-12-24. `tests/run.sh` and `tests/compare.sh` play both cities. Nothing here may assume Manhattan: starting points (`homePoint()`) and the city's name come from the level.

To merge another branch made before the seats: merge, keep its side where a line was only renamed here, run `tools/seats.py`, then look for events with a bare number for a player. `tests/ownership.py` finds those.
