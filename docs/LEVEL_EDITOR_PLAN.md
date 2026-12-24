# Level editor: the plan

Written on 2026-12-24 against `main` at `b57b721`, extended on 2026-12-25 with jobs and a saved game for each level. **Nothing of this has been built.** Read [ARCHITECTURE.md](ARCHITECTURE.md) first, and [MULTIPLAYER.md](MULTIPLAYER.md) before step 8.

**The goal:** create and change levels inside the game, together with other players at the same time. Pickups, collectables and jobs can be placed and changed, not only scenery.

**The idea:** a level is a list of edits on top of a city that the game already builds. The list is saved in a file and sent to other players. The city itself is never saved or sent.

## Decided, and suggested

Decided by the owner:

- The editor is part of the game, and ideally several people can use it at once.
- Collectables and pickups can be placed and edited.
- **Tapes placed in the editor are counted separately for each level,** never towards the 60 of the city.
- **Money and weapons found in a level do not count in the normal saved game.**
- **Jobs are offered in edited levels, and the editor can edit jobs.**

Suggested here. Build these unless the owner objects:

- Edits on top of the existing cities come first. New cities come later, by way of Minecraft: see [Later](#later).
- Custom stunt jumps are counted for each level too, like tapes.
- The host decides who may edit. A guest may not until the host allows it.
- A level is chosen on the title page, and the game starts again to load it, as it does for the other city.
- **Every level has a saved game of its own.** That carries out the decisions about tapes and money in one go: see [A saved game for each level](#a-saved-game-for-each-level).
- "Edit jobs" means both: changing the jobs that exist, as far as [Jobs](#jobs) says, and making new ones.

## Why edits on top of the city

| Way | In the game | Several people | Size | Why, or why not |
| --- | --- | --- | --- | --- |
| **Edits on top of a city** | Yes | Yes | Medium | Chosen. Uses the tiles, collision and network that exist |
| Changing the plan of the city: outline, height and use of buildings | Yes | Yes | Medium | Step 10. The same list of edits, with another kind of edit |
| Minecraft and `tools/minecraft/` | No | Yes, in Minecraft | Medium to large | Good for whole cities. Roads are traced by hand, and the game reads the data of Melbourne only |
| A new level from an empty map | Yes | Yes | Very large | `melbourne()` decides things in dozens of files, and jobs, shops and routes have fixed places |
| Blender or another editor | No | No | Medium | Neither in the game nor together |

## What was measured

On an M3 Max, `-O2`, every third tile of each city, on 2026-12-24. Two runs agreed closely.

| Work for one tile | New York | Melbourne | Where |
| --- | --- | --- | --- |
| Build it: average | 6 ms | 28 ms | Worker thread |
| Build it: slowest | 26 ms | 204 ms | Worker thread |
| Put it into the world, with upload: average, slowest | 0.3, 0.9 ms | 0.2, 0.9 ms | Main thread |
| Take it out: average, slowest | 0.1, 0.3 ms | 0.03, 0.3 ms | Main thread |

- **Every tile that was built twice came out the same** (58 tiles compared by collision, number of props and shape). So only the edits have to be saved and sent.
- Adding or moving one solid with `World::add` and `World::shift` takes a few microseconds at most, and the ground there is right at once.
- The road map and the paths for walkers together take under 7 ms to build. Speed is not what keeps roads from being edited: see [Later](#later).

Not measured: an editor over the network, and a tile with hundreds of added objects.

## How it will work

### A level

```
gridlock-level 1
id 6f1c09a2b7e4d385
name ROOFTOP RUN
city melbourne
next 1042
put 1001 kicker 48.25 7.80 316.00 yaw 1.571 size 2.60 1.80 1.00
put 1002 prop 12.00 8.90 301.50 yaw 0 kind bench
pick 1003 cash 20.50 14.30 336.00 price 0 back 120
tape 1004 -3.00 22.10 290.75
hide prop hydrant 55.10 8.40 310.20
job 1005 giver gio 20.50 8.40 310.00 yaw 1.571 pay 400 name ROOF RUSH
stage 1006 of 1005 at 1 say giver "Somebody left my van up there."
stage 1007 of 1005 at 2 car van 48.00 14.30 330.00 yaw 0
stage 1008 of 1005 at 3 drive 21.00 8.40 305.00 radius 4 time 90
change job FLAT_WHITE_RUN pay 450
```

- Plain text, one edit on each line, sorted by ID, so that two versions can be compared.
- `id` is drawn once and never changes. Finds are saved under it, so a level can be renamed or passed on. A copy that is developed further on its own gets a new one.
- **An edit gets a number that is never used again,** also after it is deleted. `next` is the next free one.
- Files are in `levels/` in the folder of the saved games. They are written like a save: to another file first, then renamed.
- Reading follows the rules of `Saves`: every value has limits, unknown lines are reported, and a damaged file is never overwritten. A level can come from somebody else, so treat it like data from the network.
- Limits to begin with: 4000 edits in a level and 400 in a tile. Measure, then change them.

### Naming what the city generated

Generated things have no name, and indices into `W.props` and `W.sol` last only while the tile is loaded. A `hide` therefore names the kind and the place, as `World::breakAt` does. If a later version of the game no longer has that thing there, the edit does nothing, and the editor lists it as lost.

Only props can be hidden at first. Walls and ledges of a building are part of its shape: they wait for step 10.

### Two ways into the world

| Edit | How | What it costs |
| --- | --- | --- |
| **Something added** | A tile of its own kind (`TK_EDIT`) lies over each part of the city that has additions. It holds only those | A small build. The city's own tile stays |
| **Something hidden** | The city's tile is built again without it, in `assemble`, before the solids of the props are placed | The table above: up to 204 ms until it is seen, but not on the main thread |

- **Without a level no such tile exists,** so the game stays identical, and `tests/compare.sh` proves it.
- `World::stream`, collision, drawing, crowd and replay then treat additions like the rest of the city.
- `Kit` already has many things for the palette: `kicker`, `ledge`, `bench`, rails, barriers, and all the props of `PROPS`.

**Replacing a loaded tile is new.** Today a tile is dropped first and built later, which would leave a hole. The new one has to be built aside and exchanged within one tick:

- Skaters and bikes keep the index of the rail they grind (`rail`, `lastRail`). They must let go first.
- Broken props come back when a tile is built again. Carry over which ones were broken.
- Two changes to a tile while it is being built must lead to one more build, not to an old result.
- The distant shape of the tile matters only once buildings change.

### Pickups, tapes and jumps

They are rules, not geometry, and are in fixed tables in `17_places.inc`. That has to change first:

| Today | Problem | Instead |
| --- | --- | --- |
| `PICKS`, `TAPES` and `JUMPS` are constant arrays | Nothing can be added | Lists filled at the start: those of the city, then those of the level |
| Both cities must have the same number of pickups and tapes | A level has its own number | The number belongs to the list |
| Saves, `Visitor` and messages use the position in the table | Deleting one shifts all later ones | A permanent ID. The originals keep their position as ID, so old saves stay valid |
| `SelfS::there` has 32 bits, and 31 pickups exist | One more fits | A list of changes, sent when they happen, like `MSG_GONE` |
| Tapes have 64 bits, and 60 exist | Four more fit | The original 60 stay as they are. Finds of a level's own tapes are a list of IDs |

- A pickup has a kind, a place, a price, and how long it stays away. `PU_CASH` exists, but no table uses it: it needs an amount.
- If a tape is deleted from a level, it no longer counts as found.
- **The counter** says "3 of 12". Tapes of a level have another colour than the original ones.
- The rules between players stay: what somebody picks up is gone for all until it comes back; tapes and jumps are found by each player.

### A saved game for each level

Each city already has a saved game of its own: `Saves::file()` answers `save.txt` or `melbourne.txt`. With a level it answers `levels/<id>.save.txt`.

- **Money, weapons, armour, jobs done, tapes and jumps are then separate** without further rules, and nothing can get from a level into the normal game. That includes the city's own 60 tapes: found in a level, they count only there.
- A level begins like a new game, so at first New York offers only the block party. A level can change what a job needs. Settings such as music and mouse speed are taken from the normal saved game the first time.
- It lies on each player's own computer, so a guest finds his things again next time, also with another host.
- Finds of the level's own tapes, and jobs of its own that are done, are lists of IDs in the same file.
- **Joining takes one more turn.** `HelloS` brings money and finds before the guest knows which level it is. The host has to send the level first; the guest then answers with what he has in it.
- While editing and trying things out nothing is saved in it.

### Jobs

Today a job is code: one `case` in `Job::script` for each of New York's twelve, and in `Job::questStep` for each of Melbourne's eight quests. Each has ideas of its own, so they cannot simply become data. There are two parts.

**Changing the jobs that exist.** What they do stays in the code. What can be changed in a level:

| What | Where it is today |
| --- | --- |
| Name, who gives it, his place, pay, what must be done before, his call | `DEF`, `QUESTS` |
| Places: where cars stand, goals, gates of a race | `AT_...`, `DROPS`, `RUN_BIKES`, `RUN_CARS`, and several dozen places written into the scripts |
| Stops of a quest | Drawn from a seed by `Missions::questPlan`. A level can fix them instead |
| Whether it is offered at all | New |

First all places have to leave the scripts for tables with names. The editor then shows them as marks in the city, and moving a mark is an edit like any other.

**New jobs** are a list of stages, done one after another. Each kind of stage is made of what the scripts use already:

| Stage | What the player does | Made of |
| --- | --- | --- |
| `say` | Hears somebody: on the spot, by phone or on the way | `talk`, `phone`, `say` |
| `go` | Reaches a place, on foot or with any vehicle | `goal` |
| `car` | Gets into a certain car | `need`, `atWheel` |
| `drive` | Brings that car somewhere, perhaps in time or without damage | `atWheel`, `goal` |
| `fetch` | Collects several things or passengers in any order | As in LOST PROPERTY |
| `race` | Races through gates against computer drivers | `raceStart`, `raceFoe`, `raceStep` |
| `tricks` | Reaches a score in a place | As in COUNCIL APPROVED |
| `chase` | Stops a fleeing car | As in THE BICKIE BANDIT |
| `police` | Gets a wanted level, or has to lose it | `Police::wantAtLeast` |

- A job fails when its time is up or its car is a wreck. Any stage can have a time limit.
- **No conditions, branches or scripts** in a level. That keeps levels safe to pass on, and the editor easy to use.
- One more kind of job, beside `QUEST` and `STREET`, runs all of them: `Job::made`. It uses `boss` and `crew` like the scripts, so several players can do it together.
- Who gives a job is somebody from the cast, or a passer-by drawn from a number.
- Texts come from others: plain letters only, at most 160 of them, and never used as a format.
- Limits: 32 jobs in a level, 24 stages in a job, and the 12 cars and 8 people that `Job` has room for.

**What has to give way to IDs.** `Missions::done` has a bit for each job, and `Job::name`, `Missions::running`, `Invitation::m` and `DEF[].need` use numbers from the tables. Existing jobs keep their numbers; new ones use their number in the level, which starts at 1000. `TAXI`, `RACE_M` and the like must not overlap with those.

**Can it be done?** Jobs are offered in every level, so an edit can spoil one. The editor checks after every edit and says which job is affected:

- Something solid stands on a place that a job uses.
- A place has no ground, or lies in the water.
- No open road leads from one stage to the next, for stages with a car. `RoadMap::route` does not know closed lanes: teach it.

This is a warning. Whoever makes the level decides, and should try the job. **"Play from this stage"** starts any stage at its place, so that nobody has to do the first four to test the fifth.

### Editing

- A new mode of play, not a page of the menu, because the city goes on: a free camera, the pointer, and a palette. The player's body stands still and safe, and the police do not look for him.
- **Place, choose, move, turn, resize, copy, delete, undo, redo.** Things snap to the ground, roof or ramp under the pointer, and to a grid if wanted.
- While something is dragged only a ghost is drawn. The world changes when it is let go.
- **One key changes between editing and playing,** at the place one is looking at, to try a ramp at once.
- Everything that can be found is shown while editing, also what has been taken. What is found, earned or done while trying does not count.
- **Warnings, not prohibitions:** in a wall, under water, on the road, on top of another. The editor cannot know whether a player can get somewhere.
- **One prohibition:** no solid things on tram tracks. A tram cannot go round.
- A stunt jump can be recorded: make the jump, and the editor takes place, direction and distance from it.

`Snap` does not hold the level, so a replay shows the city as it is now, also with things that were placed after the moment shown. **Suggestion:** forget what was recorded before the last edit.

### Traffic

Cars drive on rails along their lanes and do not feel walls. What they avoid is in `Traffic::ob`, which `Traffic::obstacles` fills in every tick with cars, trams and people. A placed object that is not listed there is driven through.

1. **List it** as a box without speed. Work out after each edit which objects are close to a lane, and list only those: `Traffic::space` looks through the whole list. Leave out what a car can pass below or drive over.
2. **Give it numbers of its own,** `FIXED = 5000` and up. Today everything from `TRAM = 4000` up counts as a tram:
   - Drivers go round things only below `TRAM`.
   - **Trams skip everything from `TRAM` up** when they look ahead (`09_trams.inc:99`), so they would run through placed objects.
   - About ten comparisons need looking at. Replace them with named questions such as `isTram(who)` and `isWalker(who)`, in a commit of its own that changes nothing.
3. **Put no cars into it.** `Traffic::put` checks only other vehicles. The same goes for cars parked at the kerb: switch the space off, but keep its number, because guests know parking spaces by number.
4. **Close a lane that is blocked entirely.** `Geo::shut` exists, and `pick` and `change` respect it. Cars already in that lane have to change lanes, turn round or vanish unseen. If every way on is closed, `pick` still takes one: the editor then says "This blocks the street".

People on foot already see solids that are near them. Their paths are not changed, so a wall right across a footway holds them up.

### Several people at once

The host runs all rules, so it also keeps the level. A guest asks; the host decides, gives the change a number, and tells everybody.

| Step | What |
| --- | --- |
| Ask | `MSG_EDIT`, by TCP: what to do, and for a change, which version of the thing the guest saw |
| Decide | May he edit? Are all values within their limits? Is there room in the level and the tile? Has somebody else chosen the thing? |
| Tell | `MSG_EDITED` to everybody, also to whoever asked: number, edit, who made it |
| Join | The whole level in parts, before `Guest::enter`. A message holds 64 KB at most. Then the guest sends what he has in this level |

- **Whatever is chosen is locked** and drawn in the colour of that player (`MAN_COL`). The lock ends when he lets go, leaves, or does nothing for a minute.
- **Each stage of a job is an edit of its own,** so two people can write one job together. A job that somebody is doing goes on as it began; changes count from the next time.
- **Undo is by player:** it takes back his own last edit, and only if nobody has changed the thing since.
- **The guest shows a ghost at once** and the real thing when the host has agreed.
- The host's order decides. If somebody deletes a tape while another player takes it, whichever reached the host first holds.
- `HelloS` compares the two cities with `worldSum`. That stays the sum of the city without a level, because the level is sent after it.
- A guest gets a copy of the level only if the host allows it.
- **Guests are not trusted.** `Host::hear` knows only `MSG_HELLO` today, and takes at most 2048 bytes. Limit how many edits a guest may ask for in ten seconds. Every new message needs a sample in `testRubbish`, and `NET_VERSION` goes up.

A shared document without a host, where changes merge by themselves, is not needed: there is always a host.

## Steps

One small change per commit. Each step leaves a working game, and without a level nothing changes.

| Step | What | Size | Needs |
| --- | --- | --- | --- |
| **1** | Permanent IDs for pickups, tapes and jumps | Medium | |
| **2** | Level files, and additions in the world | Medium | |
| **3** | Traffic and trams see what was placed | Small to medium | 2 |
| **4** | The editor, for one player | Large | 2 |
| **5** | Pickups and tapes in the editor, a saved game for each level | Medium | 1, 4 |
| **6** | Changing the jobs that exist | Medium | 5 |
| **7** | New jobs | Large | 6 |
| **8** | Editing together | Large | 5 |
| **9** | Closed lanes, stunt jumps | Medium | 3, 5 |
| **10** | Buildings | Medium to large | 4 |

Steps 1 and 2 can run side by side. So can 3 and 4, once 2 is done, and 8 beside 6 and 7: an edit to a job travels like any other.

### 1. Permanent IDs

Turn the tables into lists as described above. Change `Places`, `Visitor`, drawing, saves and `SelfS`. No visible change.

**Done when** `tests/compare.sh` says `same`, old saves of both cities load with the same finds, and the network tests pass with the new message.

### 2. Level files and additions

`src/city/09_level.inc` for the list and its file, `TK_EDIT` tiles, exchanging a loaded tile, hiding props, and `--level <file>` to start with one. Edit the file by hand for now.

**Done when**

- a level written and read again is the same, and damaged files are refused, under the memory checker;
- a harness scene places, moves and removes 200 things around a moving player, and nothing is left behind in `W.cell`, `W.rcell` or the slots;
- somebody grinding a rail that is removed falls off without an error;
- `tests/compare.sh` says `same` without a level, and `tests/run.sh tsan` passes.

### 3. Traffic

First the named questions for `who`, with no change. Then points 1 to 3 above.

**Done when** a scene in both cities, with a ramp in one lane, a box at a junction and a box beside a tram track, runs for five minutes: no car or tram overlaps an object, and cars still get through.

### 4. The editor

`src/23a_editor.inc`, with an entry in `tests/layers.py`: camera, pointer, palette, ghost, undo, warnings, saving, and the change between editing and playing. The rules for an edit (limits, IDs, undo) belong beside the list in `city`, so that the harness and the host can use them without a screen.

**Done when** the owner has built a small skate spot with it, played it, and loaded it again the next day. The tests hardly cover menus and do not cover the real window, so somebody has to play it, in the Cocoa and the SDL build.

### 5. Pickups and tapes

The palette for things to find, the counter, and `Saves::file()` for levels.

**Done when** a scene finds two of three tapes in a level, deletes one of these, starts again and reads "1 of 2"; and the 60 of the city have not changed. Money and weapons from the level are not in the normal saved game, whose file is the same byte for byte.

### 6. Changing the jobs that exist

1. Move all places out of the scripts into tables with names. No change: `tests/compare.sh` says `same`.
2. Let a level change what the table in [Jobs](#jobs) lists, and switch a job off.
3. The marks in the editor, and the check whether a job can still be done.

**Done when** `harness jobs` plays every job and quest to its end in a level that has moved each giver and at least one place of each job, and a wall on Murray's yard brings a warning that names his jobs.

### 7. New jobs

First `say`, `go`, `car` and `drive`, which make a whole job. Then the other kinds, one for each commit, and "Play from this stage".

**Done when**

- the harness plays a job of every kind of stage, alone and with four players, to success and to failure;
- a job that needs another one is offered only after that, also after starting again;
- damaged jobs (a stage without a job, texts that are too long, 1000 stages) are refused;
- the owner has made a job of five stages in the editor, without touching the file.

### 8. Editing together

The messages, locks, permission from the host, and undo by player. Take one thing after another: first guests who only watch, then guests who edit.

**Done when**

- a network test with a host and two guests makes 500 random edits with 5% loss, and all three have the same level at the end;
- a guest who joins in the middle has it too;
- two who reach for the same thing get one lock;
- damaged, excessive and forbidden requests change nothing;
- two people have built something together on two computers.

### 9. Closed lanes and stunt jumps

**Done when** a wall across a street empties it within a minute instead of filling it, traffic elsewhere goes on, and the street fills again when the wall is gone. A recorded jump can be done again, and is counted for the level.

### 10. Buildings

Edits to a `Lot` or `MelHouse`: outline, height, use, colour, or an empty lot. Near and distant tile are both built again. New York decides its lots by the number of the block, so find out first how to name one building there.

**Done when** a house in each city can be raised, replaced and removed, looks right from near and far, and is solid where it is seen.

## Risks

| Risk | Answer |
| --- | --- |
| Conflicts with work on several players: `17_places.inc`, `18_missions/`, `22a_session/` and `24_game.inc` are busy files | Do steps 1 and 6 in one go each, when no other branch has changes to those files. Look at `git worktree list` first |
| A later version of the game moves what a level has hidden | The edit does nothing and is listed as lost. The first line of the file has a version |
| Too many things in one place | Limits by tile and level, measured in step 2 |
| Hidden tiles in Melbourne take up to 0.2 s | The old tile stays until the new one is there |
| Damaged or hostile levels | The same limits for files and messages, tested with rubbish |
| An edit makes a job impossible | The check and its warning, "Play from this stage", and switching the job off |
| Kinds of stages grow into a language | New kinds only when a level needs one. No conditions |
| Somebody ruins a level | Permission from the host, undo, and a copy of the file when a session starts |

## Later

- **Roads and tracks.** Cars, junctions, parking spaces and messages know lanes by number, so a change needs a new start of the city. It also needs an editor for the network of roads itself.
- **New cities through Minecraft,** with this editor for the last touches. The game must first be able to read the data of any city: today only Melbourne's reading code exists. See [ARCHITECTURE.md](ARCHITECTURE.md#the-second-city).
- **Paint shops and stalls** made in the editor.
- **Rewriting the existing jobs as stages.** Only if it is ever worth it: they do things no list of stages can.
- **Passing levels on** over the internet.
