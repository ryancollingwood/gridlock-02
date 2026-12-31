# Multiplayer

The plan for 8 or more people in one shared city: free roam first, then races and contests, fighting, and jobs together. Decided with the repository owner on 2026-12-23.

**Where it stands:** milestone 1 is done: everything that belongs to a player is in a `Seat`. Alone, the game plays as before. Melbourne is merged. Up to eight players share one city over the home network, each with traffic, people and police of their own, and can race and do jobs together. They also share pickups and paint shops. A game between two real Macs has worked; a long one has not been tried.

**What comes next,** and what can be done side by side: [MULTIPLAYER_PLAN.md](MULTIPLAYER_PLAN.md).

## Decisions

| Question | Decision |
| --- | --- |
| Connection | Home network first |
| Order | Playable between Macs, then the Windows and Linux port, then the other ways of playing |
| Host | One player's game runs the city; the session ends when they quit |
| Jobs | One shared job at a time in the city, and beside it one for each player who is alone in his. Everybody is asked, a countdown runs, and those who accept are teleported to where the job starts. All who are in it at the end are paid |
| Races | Free for all, not together. Paid by finishing place |
| Places | Some jobs have a limit: a race has four, the size of its grid. When all are taken the countdown ends and the job begins. When nobody else has joined by its end, whoever asked does the job alone |
| Jobs and the police | Whoever is wanted has to lose the police before starting or joining a job |
| Personal jobs | Skate spots, cab shifts and police shifts are for one player each. Nobody is asked, and any number can run beside a shared job |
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

Protocol 24 also separates clients with the old Windows street-prop layout: street-side tree kinds, turns and rubbish-bag positions now draw random values in the same
order as macOS. Both peers need the updated version, even though the packet fields are unchanged.

- No two computers have to calculate the same result. Shots, crashes and arrests are decided in one place.
- A guest's camera runs on the guest, so looking around is immediate. Moving takes one trip to the host and back; milestone 3 measures whether that is good enough. If not, predict walking and skating on the guest first. Cars come last, because their soft bodies are hard to predict.
- Host and guest are separate processes, so `cars`, `life`, `police` and `W` can stay global. One object for the whole simulation is not needed.

### Seats

`Seat` ([`08_seat.inc`](../src/snapshot/08_seat.inc)) holds what belongs to one person. `gSeat` points to the one whose turn it is.

- Code about *the player* uses `gSeat->hero`. The tick goes through the seats and sets `gSeat` for each (`Game::act`).
- Code about *the city* (traffic, crowd, police, parked cars, jobs) runs once and must say which seats it means: the nearest, any, or all. `seats()` are those with somebody in them; `nearestSeat(p)` and `fromSeats(p)` find the closest along the ground, `awayFromSeats(p)` measures through the air.
- With one seat the game must stay **identical**. `tests/compare.sh` checks that for every commit.

What a seat holds:

| Member | What |
| --- | --- |
| `hero`, `dash`, `viewer`, `keys`, `in`, `bikeKeys` | State, messages, viewpoint and keys, as values |
| `player`, `sk8`, `moments` | Pointers, because these types are defined later, with the rules. `Seated<Player> gPlayers(&Seat::player);` makes one for each seat |
| `no()`, `driver()`, `ped()` | The seat's number, and what vehicles and events call this player |

Rules for new code:

- **There are 8 seats, and `gTaken` of them are in use:** 1, until `sitDown(p)` lets somebody in. It does not shrink when somebody leaves; `seats()` skips empty ones, and `playing()` counts. Never loop over `gSeats` itself.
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

**Still about one player:** `Missions`, the snapshot, the cameras and the statistics in `Front`.

**Done when** all scenes compare as identical.

### 2. Several players in one process, without a network (large)

1. [x] A `party` scene in the harness (`harness party <seed> <seconds> <players>`): every second player drives about far away, the others press random keys close to the first.
2. [x] The city loads around everybody (`World::all`). Tiles that only others need are `bare`: solid, but not on the graphics chip.
3. Several seats at once:
   - [x] Traffic, trams, parked cars. One player who jumps elsewhere no longer resets the streets of the rest.
   - [x] Crowd. `Life` keeps a `Circle` for each player. Everybody deals with the nearest player; players who stand together share one crowd.
   - [x] `unseen()` and the other questions about sight ask everybody.
   - [x] Police. `Police::hunt` keeps what is known about each player: where he was last seen, the search, the reports. Every officer, car and helicopter has a `prey` and acts during that player's turn, so `gSeat` is the one he is after and `his()` what is known about him.
   - [x] Places. What lies about, dropped money and the paint shops are shared: what one player takes is gone for all until it comes back. `Places::visitor` keeps what belongs to each: tapes, unique jumps, cleared skate spots, the paint job he is in, bonuses for damage, and the dip to black (`Places::dip`), so it can be dark around several at once. `harness shops` and `harness dips` try it.
   - [x] Wreckage. Loose pieces stay for four minutes, as long as any player is within 190 m, through the air (`awayFromSeats`). `harness around` tries this and the pigeons.
   - [x] Pigeons. There are 20 (`BIRD_N`), and every player or group of players who stand together gets the same part of them (`Life::shareBirds`). A bird that changes hands goes there when nobody can see it, and flies off first if somebody does.
4. [x] Limits. The lists have a fixed length, and `vehicleSlots()`, `personSlots()`, `figureSlots()` and `Traffic::agents()` say how much of them is in use: for one player as before, and more for each other one. With eight: 156 vehicles, 156 passers-by, 600 distant figures and 980 drivers. More than 999 drivers need other numbers in `Traffic::Ob::who`.
5. [x] Each player has their own wanted level. The whole city has 14 police cars for one player and two more for each other one, up to 28, and shares them among those who are wanted. There is one helicopter. `harness hunted <seed> <seconds> <players>` tries it.

**Measured on 2026-12-24,** eight players for one simulated minute, `-O2`, with other tests running at the same time:

| City | Average picture | 1 in 100 longer than | Cars around a driver | People around a driver |
| --- | --- | --- | --- | --- |
| New York | 1.07 ms | 3.5 ms | 33 to 40 | 20 to 35 |
| Melbourne | 0.81 ms | 1.6 ms | 56 to 65 | 24 to 43 |

Before the limits were raised, a driver in New York had 21 to 25 cars and 6 to 15 people around him. These times leave out drawing.

**For now nobody can take a car that another player sits in.** Whether that is allowed belongs to milestone 6.

**Done when** 8 spread-out bots run for 10 simulated minutes without sanitizer errors. Aim: under 5 ms on average per picture on the host, and none above 16 ms once loading is over.

### 3. Free roam between Macs (large)

It works between two real Macs. **Open: playing for longer, and judging how driving feels.** Races and shared jobs go over the network too.

**To play:** MULTIPLAYER on the title or in the pause menu. One player opens a city; the others see it in the list, or type the address that the host's page shows. Everybody needs the same version. A guest whose game shows the other city is sent there first.

**How it works** ([`net.h`](../src/net.h) and [`22a_session.inc`](../src/22a_session.inc)):

| File | What |
| --- | --- |
| `net/01_bytes.inc`, `02_packing.inc` | `Writer` and `Reader`. One function `pass(io, x)` for each type does both, and checks every value while reading |
| `net/03_sockets.inc` | `Udp`, `Tcp`, `Door`. None of them ever waits. `gWeather` loses and delays packets for tests |
| `net/04_stream.inc` | Every thing in the city has a numbered slot. `Teller` sends a slot when it has changed, near things more often, and again when its packet was not confirmed. `Listener` takes packets apart |
| `22a_session/02_likeness.inc` | `sitDown`, `standUp`, and `SelfS`: what one player's own screen needs |
| `22a_session/02a_building.inc` | `Building`: changing a level together. Who may, who holds which thing, undo for each player, asking and answering |
| `22a_session/03_host.inc` | `Host`: lets guests in, takes their keys, tells them the city |
| `22a_session/04_guest.inc` | `Finder` looks for open cities. `Guest` keeps what it hears and shows it a moment later, smoothly between two reports |

- **Order in a picture.** Host: `host.hear`, ticks, `host.tell`. Guest: `Game::lookOn` instead of ticks.
- **What must arrive** goes by TCP: joining, chat, messages on the screen, sounds, effects, clothes, dents, things knocked over.
- **Chat** ([`20a_chat.inc`](../src/20a_chat.inc)). Y opens a line, ENTER sends it, ESC closes it. While it is open, `talk` in `24_game.inc` takes the keys before the game sees them, and whatever was held down is let go. The mouse still works. A guest sends `MSG_SAY`, which holds only the text. The host adds seat and name and tells everybody, the sender too, with `MSG_CHAT`. A message has up to 100 plain letters. A player's own game lets him send four in ten seconds, and the host takes no more than eight from each guest.
- **Levels.** The host can open a city with a level loaded. `WelcomeS` names it, `MSG_EDITED` brings it in parts, and the guest answers with `MSG_MINE`: what he has in his own saved game of this level. Until then the host tells him nothing else. `MSG_EDIT` asks for a change, `MSG_ANSWER` says yes, or no and why, `MSG_SHARED` says who holds what, who can build (`May`: nobody, the host, everyone) and whether the others may keep a copy. `Building::lets` is the one place that decides it, and `Editor::offered` says whether the game shows the key for building. Everything goes through `Building::decide`, the host's own changes too. A guest can ask 200 times in ten seconds, with up to 32 changes each. See [LEVEL_EDITOR_PLAN.md](LEVEL_EDITOR_PLAN.md), step 8.
- **Maps of somebody's own.** `HelloS` says which map a guest has. If it is another one, he gets the file in parts (`MSG_MAP`) and a refusal (`SORRY_MAP`), and his program starts again with `--map <file> --join <address>`. Everybody who comes in gets the whole map before the level. `MSG_STEP` is one change that the host has done, and `MSG_LAND` what `MapRoom::sum` has to be afterwards. A guest whose sum is another asks for the whole map with `WANT_LAND`, at most every five seconds. The sum includes the height of water and the puddles. See [LEVEL_EDITOR_PLAN.md](LEVEL_EDITOR_PLAN.md), step 16.
- **All that a guest can say by TCP:** `MSG_HELLO`, `MSG_SAY`, `MSG_EDIT` and, once, `MSG_MINE`.
- **To send something new,** add it to a struct that has a `pass`, with its limits, and raise `NET_VERSION`.
- **People of the story** have `CAST_N` = 108 slots: eight for each of eight jobs, twelve who offer work, and 32 for the new jobs of a level. An empty slot sends nothing. Somebody who walks within 160 m costs about 0.35 KB/s for each guest. The 52 slots that came with several jobs cost the host about 0.3 µs for each guest and tick while they are empty.
- **Leaving.** The city of a guest's own computer is gone while he visits, so his program starts again afterwards, with `--note` to say why. `--join <address>` joins at once.
- **Pausing** only opens the menu. Replays and sleeping are off. Time and weather are the host's.
- **Saving.** Guests keep money, weapons, armour, trick scores, tapes, unique jumps and the skate spots they have cleared, saved every five seconds or so on their own Mac. Jobs done count for the host.
- **In the background** host and guest go on without drawing.

**Safety.** Only addresses of a home network are let in or called. There is no password: anybody in the same network can join an open city. Nothing is encrypted. Every value is checked, and `harness rubbish` feeds damaged messages to both sides under the memory checker.

**Measured on 2026-12-24,** one host and seven guests on one Mac, 5% of the packets lost, 50 ms each way:

| What | Result |
| --- | --- |
| Rules and sending, per picture of the host | 1.4 ms in the middle, 3.5 ms for one in a hundred |
| Sent to each guest | about 490 KB/s, so 3.4 MB/s for seven |
| How far a guest's picture is behind the newest report | 63 to 78 ms. The delay of the network comes on top |

Open:

- [ ] Two real Macs over Wi-Fi for 30 minutes. Does driving feel right? If not, first show less late (`Clock`), then predict walking and skating on the guest.
- [x] Chat. Nobody has tried it in a real window yet.

**Then stop and play**, before the port and the other modes.

### 4. Windows and Linux (large)

Stage 3 of [the restructuring plan](REARCHITECTURE.md), then a small `platform` layer (window, input, sound output, files, sockets) using SDL, then lettering with a font library and free fonts.

**Done when** a Mac, a Windows and a Linux computer share one city.

### 5. Races and contests (medium)

The rules of races work inside one program, brought forward on 2026-12-24 (`18_missions/11_races_together.inc`): the four street races, a lap of The Pit, the two races of the story in New York and Hook Turn Heroes in Melbourne.

- **The grid.** Four places, for the same car. Who stands in front is drawn by lot. Computer drivers take the places that are left. Nobody has to bring a car.
- **On the way.** Every racer has his own next gate, place and rivals, and sees only his own gates. Whoever is without wheels for 12 seconds gets new ones at his last gate. Computer drivers follow the first of the players. There is little traffic around racers only (`Traffic::thin`).
- **The prizes.** The first gets the whole purse, the second a half, the third a quarter, the fourth a tenth, paid at the line. Computer drivers take the prize of their place with them. Whoever races only against the computer and has won before gets less, as in the game for one.
- **The end.** 30 seconds after the first player is in, or 90 after the first computer driver. Whoever is still on the way gets nothing. Then everybody in it reads the results.
- In The Pit computer riders follow the course (`Job::dirt`), and a car does not count as wheels. Alone it is still a lap against the clock.
- When any player wins, the race counts as won in the host's story.

`harness race` runs them all. Open:

- [ ] Contests for tricks and stunts, with the scores that exist.

### 6. Against each other (medium)

- Player hits player with fists, guns and cars. A host setting turns it off.
- The host judges a shot by where the target was on the shooter's screen, within a small limit.
- Cops against robbers: some players spawn as officers and use the existing arrest rules.

### 7. Jobs together (large)

The rules are in `18_missions/10_jobs_together.inc`:

- **Asking.** Whoever stands beside somebody with a job presses E. Everybody is asked, and 30 seconds run. T joins, T again leaves. `placesIn` says how many can join; when all places are taken it begins at once. The place of whoever asked is kept while the police are after him. When the time is up and nobody else has joined, he does it alone.
- **The police.** Whoever is wanted can neither propose nor join, and an acceptance is void as soon as he is wanted. Once he has lost them he can press T again.
- **The start.** Those who have accepted are taken there. The place is loaded while the countdown runs.
- **Several at once.** `Missions::jobs` has room for one job for each player, and nobody is in two. At most one of them is `shared`. It stops being shared when only one player is left in it, and never is again: he goes on alone, at the same stage and with the same cars, and somebody else can propose the next one. While one is shared nobody is asked: whoever has nothing to do begins the next job or race by himself, with E or T, as soon as its streets are loaded (`Missions::byHimself`). A job that nobody has joined is not shared from the start. The same job does not run twice, and is not on offer while somebody does it.
- **What one does alone.** Skate spots, cab shifts and police shifts begin with E, for whoever presses it and at once (`Missions::personal`). They run in a `Job` of their own, like the others. Only the invitation to a shared job comes first: while it is open, none of them is offered. Two can skate the same spot. Two drivers do not get the same fare, each officer has a suspect of his own, and neither appears in front of another player (`othersSee`).
- **Changing over.** Those who are alone in a job are asked to join, too. They are told that they would give theirs up. What a shift has earned stays theirs.
- **What jobs share.** The streets are as empty as the job that wants them emptiest asks for (`traffic.ease`), and thinner around everybody in a race (`traffic.thin`). Trams have no power while anybody does the quest that needs that. Gangsters are after the players in the job that hired them: `band` is its number, and `Police::marked` says who that is. Lights carry the players who see them (`beacons.who`). Messages to the pager, a job to try again and the rest between two jobs belong to each player: `Missions::Worker`.
- **The job.** Everything that belongs to one is in a `Job`, with the scripts as its members; `Missions` keeps what belongs to the city. `missions.job` is the first of them, and the only one as long as somebody plays alone. The scripts were written for one player: with several they speak to the `boss` of the moment, who is whoever sits in the car that the job is about, or else whoever is clearly nearest to the goal. So each of them can move it on. `tellAll` passes tasks, goals and messages on to the others. Races have no boss: see milestone 5.
- **What the others do.** Only players in the job count for it, not whoever happens to be there. Everybody in it reads the same count, time and meter.
  - Block Party and Council Approved: anyone does the flip and the rail, and the points of all add up (`Job::tricked`). They count from the moment the target is set, and only at the place of the job; whoever is elsewhere is told so. What somebody has scored stays when he is killed or leaves. The job is over when nobody has been at the place for 15 seconds, not when one player rolls away. This stays so when the others have left the city.
  - Zoom Zoom and Flat White, Run: a blue light and a blue dot on the map show the stop after the current one, as long as there are two players in the job (`Job::nextStop`). Whoever is at the current stop delivers, also without the BMX. In Zoom Zoom everybody gets the tip for the time left.
  - Lost Property: anyone finds a tourist, also two at the same time in different places.
  - The Bickie Bandit: every car beside the hatchback wears it down, so two are twice as fast. Anyone can find it. Here and in the other jobs with ramming, only crashes of players in the job count (`Job::rammed`).
- **The end.** Everybody in it gets the full pay, or a quarter each when the job was not in its turn. Whoever is killed or arrested is out. If it was about to get dark around him for the next step of the job, that step is done to one of the others. When nobody is left the job has failed, and those who were in it last can press T to ask everybody again, or to try by themselves while others share a job.
- **Nothing vanishes in view.** People whom a job has left behind stay while somebody looks at them (`unseen`), however far away he is, up to 260 m. The next job takes a place with nobody left in it, or else with nobody whom a player sees (`Missions::vacant`). So the running job is not always the first one in `Missions::jobs`. Whoever has work again walks back to his place from where he stands (`Missions::comesBack`). A car that the computer drives for a job glides along its route when it is stuck. With several players it waits until nobody sees that, but at most 15 seconds, so that no job hangs (`Driver::PATIENCE`).
- Conversations do not stop anybody: they are heard on the way. If somebody comes to town in the middle of one, so is the rest of it.
- The story belongs to the host: jobs done count in the host's saved game.
- **What is open** (`Missions::offered`, `questOpen`, `racesOpen`). Alone, the jobs come in the order of the story. While more than one player is in the city:
  - In New York all jobs are open from the start, except The Lot, which still needs the three before it. The street races are open, too, and count as always.
  - A job before its turn pays a quarter and is not ticked off. It comes back in its turn, with its call and for full pay. A job that is done can be done again for a quarter, The Lot as well. Whoever stands there, and everybody who is asked, is told about the quarter.
  - `Job::early` and `Job::repeat` are decided when the job begins, so nobody who comes, goes or finishes another job changes them.
  - Murray has two jobs at the same place, and so has Mina. One of the two is shown, first the one that the story waits for. T brings the other. They do not run at the same time.
  - In Melbourne everything but Last Tram Home is open from the start, and counts.
  - When one player is left, the order of the story is back. A job that he is in goes on under the terms it began with.
  - Murray's Motors and Lorraine's yard wait for the story.

`harness crew` plays the rules of one job, `harness solo` those of several at once, `harness early` what is open in a new game and what the story counts, `harness eyes` what must not vanish or glide while somebody looks, `harness share` what everybody can do for a job, `harness shifts` a whole evening with six players (three jobs, a skater, a cab and two officers), and `harness jobs <seed> <seconds> 4` every job and quest with four players.

Open:

- [x] Reviewing the scripts one by one: what could the others do meanwhile? The five in which only the leader counted are changed: see "What the others do" above. In the rest they ram, escort, draw the police or race.
- [x] The host's story jobs that need a first job done: with several players nearly all are open in a new game. See "What is open" above.

## Tests

| When | What |
| --- | --- |
| Every commit | `tests/run.sh`, and `tests/compare.sh` identical for one player |
| Milestones 1 and 2 | Also `asan` and `tsan`, and `party` with a time limit |
| Anything about the network | `tests/net.sh`, after `tests/run.sh`: hosts and guests on one Mac, with and without delay and loss. `net_compare.py` checks that guests see the host's positions, money and wanted levels. The test moves players about, and the host is silent while it loads the new place: for a moment after that, guests may be late by as long as the silence, but never show a place where nobody was. The same goes when drawing holds the host up for more than 0.1 s, which `net_compare.py` adds up. `net_busy.py` says when no processor core was free: such a run counts for nothing. `harness together` plays a paint job, a shared job and a street race with two guests, who press keys and drive by what they are told. Host and guests also write to each other, and `harness chat` tries the keys and limits of that. `harness builders` changes one level with two guests, at 5% loss, and all three must have the same one in the end. `harness town` does the same with a map: land, roads and houses. Also the menu page, and damaged messages. It takes one minute |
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
