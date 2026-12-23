# Multiplayer

The plan for 8 or more people in one shared city: free roam first, then races and contests, fighting, and jobs together. Decided with the repository owner on 2026-12-23.

**Where it stands:** milestone 1 is done: everything that belongs to a player is in a `Seat`. There is one seat, and the game plays as before. Milestone 2 waits for the Melbourne map to be merged.

## Decisions

| Question | Decision |
| --- | --- |
| Connection | Home network first |
| Order | Playable between Macs, then the Windows and Linux port, then the other ways of playing |
| Host | One player's game runs the city; the session ends when they quit |
| Jobs | One job at a time in the city; anyone may join it, and all who joined are paid |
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

- Code about *the player* uses `gSeat->hero`. The tick will go through the seats and set `gSeat` for each.
- Code about *the city* (traffic, crowd, police, parked cars, jobs) runs once and must say which seats it means: the nearest, any, or all.
- With one seat the game must stay **identical**. `tests/compare.sh` checks that for every commit.

What a seat holds:

| Member | What |
| --- | --- |
| `hero`, `dash`, `viewer`, `keys`, `in`, `bikeKeys` | State, messages, viewpoint and keys, as values |
| `player`, `sk8`, `moments` | Pointers, because these types are defined later, with the rules. `Seated<Player> gPlayers(&Seat::player);` makes one for each seat |
| `no()`, `driver()`, `ped()` | The seat's number, and what vehicles and events call this player |

Rules for new code:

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

**Still about one player, for milestone 2:** `Places` (the landlady, the paint shop, unique jumps), `Police` (one search, one wanted level at a time), `Missions`, `Game::nobodys`, the cameras, the statistics in `Front`, and every use of `gSeat` in the traffic, crowd, parked cars and police.

**Done when** all scenes compare as identical.

### 2. Several players in one process, without a network (large)

1. A `party` scene in the harness: 2, 4 and 8 bots, together and spread across the city.
2. `World::stream` takes a list of places. The host does not upload pictures of tiles that only others need.
3. Traffic, crowd, parked cars and police work around several seats. `unseen()` asks all of them, so nothing appears in front of anybody.
4. Raise the limits (72 vehicles, 72 passers-by) in steps, measuring each time, and share them out fairly. The recorder and the 8 and 16 bit indexes must follow.
5. Each player has their own wanted level. The number of police is capped for the whole city.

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

## Beside other work

The Melbourne map is being made on `claude/melbourne-map-port-665476` and changes tile loading, traffic, crowd, parked cars and driving. Merge it before milestone 2 starts. To merge:

1. `git merge -X ours multiplayer` on the Melbourne branch. It keeps the Melbourne side where a line was only renamed here.
2. Run `tools/seats.py`, which renames what Melbourne added.
3. In `Game::sane`, replace the two lines `static vec3 well = homePoint();` and `static int n = 0;` with `Player &him = *gSeat->player;`. In `Game::init`, add `gSeat->player->well = homePoint();`.
4. Run `tests/run.sh`.

A trial on 2026-12-24 with Melbourne's uncommitted files, without the line in `Game::init`, compiled and passed short runs of `saves`, `drive` and `chase`.

Nothing here may assume Manhattan: starting points and the city's name come from the level.
