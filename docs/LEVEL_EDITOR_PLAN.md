# Level and map editor: the plan

Written on 2026-12-24, extended on 2026-12-25 with jobs, a saved game for each level, and new maps. Brought up to date with the work on several players as of `e80a274`; the times were measured before that, at `b57b721`. **All steps are built.** Checked against the code on 2026-12-26: what was promised and is missing is under [Still missing](#still-missing), and what only people can check is under [Steps](#steps). Read [ARCHITECTURE.md](ARCHITECTURE.md) first, and [MULTIPLAYER.md](MULTIPLAYER.md) before step 8.

**The goal:** create and change levels inside the game, together with other players at the same time. Pickups, collectables and jobs can be placed and changed, not only scenery.

**The idea:** a level is a list of edits on top of a city that the game already builds. The list is saved in a file and sent to other players. The city itself is never saved or sent.

**A new map** is a city that did not exist before: land, roads and buildings from a file instead of from the program. Pickups, jobs and everything else come from a level on top of it, as in the other cities. So there are two parts: levels (steps 1 to 10) and [new maps](#new-maps) (steps 11 to 16).

## Decided, and suggested

Decided by the owner:

- The editor is part of the game, and ideally several people can use it at once.
- Collectables and pickups can be placed and edited.
- **Tapes placed in the editor are counted separately for each level,** never towards the 60 of the city.
- **Money and weapons found in a level do not count in the normal saved game.**
- **Jobs are offered in edited levels, and the editor can edit jobs.**
- **New maps can be made too.**

Suggested here. Build these unless the owner objects:

- Levels on top of the existing cities come first: new maps need the same editor. Step 11 needs none of it and can begin at any time.
- New maps are made in the game, from an empty one, from a copy of Melbourne, or from a Minecraft world. New York cannot be copied: it is laid out by rules in the code, not by data.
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
| A new map, made in the game | Yes | Yes | Very large | The second part of this plan. Melbourne's form of data can hold any map |
| Minecraft and `tools/minecraft/` | No | Yes, in Minecraft | Medium, once maps are files | One of the ways to begin a map: step 12 |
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
- **All streets can be laid out anew in a moment:** `RoadMap::build`, `WalkNet`, `Traffic::init` and `Streets::init` together take about 15 ms in Melbourne and 45 ms in New York.

Not measured: an editor over the network, a tile with hundreds of added objects, the picture of the city plan (`Chart`) after a change, and maps larger than Melbourne.

## How it will work

### A level

```
gridlock-level 1
id 6f1c09a2b7e4d385
name ROOFTOP RUN
city melbourne
next 1042
put 1001 kicker 48.25 7.80 316.00 yaw 1.571 size 2.60 1.00 1.80
put 1002 prop 12.00 8.90 301.50 yaw 0 kind bench
pick 1003 cash 20.50 14.30 336.00 price 0 back 120 sum 250
tape 1004 -3.00 22.10 290.75
hide 1008 hydrant 55.10 8.40 310.20
hide 1009 tape 17
job 1010 giver gio 20.50 8.40 310.00 yaw 1.571 pay 400 name ROOF RUSH
stage 1011 of 1010 at 1 say giver "Somebody left my van up there."
stage 1012 of 1010 at 2 car van 48.00 14.30 330.00 yaw 0
stage 1013 of 1010 at 3 drive 21.00 8.40 305.00 radius 4 time 90
giver 1020 thief -188.00 1.20 604.50 yaw 0.500
place 1021 flatwhite 2 -60.00 1.00 240.00
change 1022 flatwhite pay 450 needs nothing name FLAT WHITE, FAST
call 1023 flatwhite Dex! Bring a lid this time.
change 1024 council closed
jump 1025 52.10 9.30 316.00 yaw 1.571 far 14.200 fall 1.350 name OVER THE LANE
decal 1026 text-block 40.20 10.10 318.00 face 0.000 0.000 1.000 turn 0.000 size 3.600 1.000 colour 3ad0e8 wear 20 edge dark text RAIL 427
decal 1027 crack-long 44.00 8.30 322.00 face 0.000 1.000 0.000 turn 0.700 size 3.000 0.900 colour 18161a
ambient 1030 steam 12.00 8.90 301.50 radius 0.400 amount 150 hours 18 6
ambient 1031 light 14.00 11.20 301.50 radius 9.000 amount 100 colour pink
ambient 1032 car 48.00 8.90 330.00 yaw 1.571 kind muscle
hide-ambient 1033 hydrant 55.10 8.80 310.20
end
```

All of this is what `src/city/06a_level.inc` reads and writes. `size` is length, height and width. A `jump` begins where the player took off; `far` is how far he flew, and `fall` how much lower he came down. A `decal` has its middle on a surface; `face` is where that surface faces, `turn` its turn on it against the clock, `size` width and height. `colour`, `wear` (0 to 100), `fade` (100 is all there) and `edge` can be left out; `text` comes last and goes to the end of the line. The names are in `src/city/05i_decals.inc`. `ambient` makes a place alive: the kinds, with what each may have, are the table `AMBIENTS` in `src/city/05g_ambient.inc`. `hours` are full hours of the clock, from and to; without them it is always there. `hide-ambient` switches off steam, a hydrant or a fountain of the city.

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
- A level begins like a new game, so whoever plays New York alone is first offered only the block party. A level can change what a job needs. With several players nearly everything is open from the start (`Missions::offered`), in levels too. Settings such as music and mouse speed are taken from the normal saved game the first time.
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
- **Everybody in the job counts,** as in the existing ones: the points of all add up (`Job::tricked`), anyone delivers or collects, a blue light shows the stop after this one (`Job::nextStop`), and only crashes of players in the job count (`Job::rammed`).
- **What is open** follows the same rule as in New York: alone, a job waits for those it needs; with several players it can be done before its turn, for a quarter of the pay, and is not ticked off (`Job::early`, `Job::repeat`).
- Two jobs may have their giver at the same place. One is shown, and T brings the other. `Missions::samePlace` knows only `DEF` today.
- Who gives a job is somebody from the cast, or a passer-by drawn from a number.
- Texts come from others: plain letters only (`plainText`, as for chat), at most 160 of them, and never used as a format. Typing them in the editor can use what `Chat::event` does with keys: while a line is open the game sees none of them.
- Limits: 32 jobs in a level, 24 stages in a job, and the 12 cars and 8 people that `Job` has room for.

**What has to give way to IDs.** `Missions::done` has a bit for each job, and `Job::name`, `Missions::running`, `Invitation::m` and `DEF[].need` use numbers from the tables. So do `Worker::soon` and `Worker::failed`. Existing jobs keep their numbers; new ones use their number in the level, which starts at 1000. `TAXI`, `RACE_M` and the like must not overlap with those.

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
- **Guests are not trusted.** Besides `MSG_HELLO`, `Host::hear` knows only `MSG_SAY`, the chat, and takes at most 2048 bytes. **Chat is the pattern for edits:** the guest asks, the host checks and adds who it was, and everybody is told, the sender too. `Pace` limits how much a guest may say in ten seconds; edits get one of their own. Every new message needs a sample in `testRubbish`, and `NET_VERSION` goes up.

A shared document without a host, where changes merge by themselves, is not needed: there is always a host.

## New maps

### What there is to build on

Melbourne is not laid out by code. It is data, and most of what turns this data into a city would do the same for any other:

| Part | Made from | Works for another map |
| --- | --- | --- |
| Ground, water, collision (`CellMap`, `World::groundMel`) | A grid of 1 m cells: height, and what covers it | Yes |
| Lanes, junctions, signals (`RoadMap::lay`) | A list of nodes and roads | Yes |
| Footways and crossings (`WalkNet::buildMelbourne`) | The roads | Yes. Its paths through gardens and lanes are in its `CityDef` |
| Ordinary buildings (`melHouse`) | An outline, a height, colours | Yes |
| Radar and city plan (`Chart::buildMelbourne`) | Cells, houses, roads | Yes |
| Parking spaces, traffic, crowd | Roads and footways | Yes |
| Landmarks (`melWalls`) | Columns of blocks from Minecraft | Yes, but nobody wants to build them cell by cell |
| Trams (`tramLines`) | Names of streets | Yes: the map lists the streets of each line |
| Districts, home, hospitals, police stations, paint shops | Tables of its `CityDef` | Yes |
| Quests, pickups, tapes, stunt jumps, trick spots | Tables in the code | No: they have to come from the level |

What stood in the way until step 11 was that the game asked "is this Melbourne?" in 39 files. That one question meant at least four things: which side they drive on, whether the land is a grid of cells, which tables of places count, and how things look and are called.

### A map file

`maps/<id>.map` in the folder of the saved games. The start is text: name, side of the road, where home is, roads, houses, districts, tram lines. Then follow the cells, packed as in `00_melbourne_data.inc`. The exact format is described at the top of `src/city/05c_map_file.inc`.

- `id` works like that of a level. A level names its map by it: `city newyork`, `city melbourne` or `city 6f1c...`.
- `Inflate` unpacks and `Deflate` packs. Melbourne's 8 MB of cells take 443 KB, so sending a map to a guest is no problem.
- **Size:** 512 x 512 m to begin with, and up to that of Melbourne, 1088 x 1626 m. The collision grid of `World` ends at about 4096 x 2720 m.
- Maps come from others, like levels: check sizes before memory is taken, every number, every index from a road to a node, and what `Inflate` returns.

### Land

Tools with a round brush: raise, lower, flatten, smooth, ramp between two points, and paint what covers the ground (`LandCover`: road, footway, plaza, grass, earth, water and so on). Painting water lowers the ground to its bed, and gives the water a height of its own: see below.

- A change of cells rebuilds their tiles, and the neighbour's when it reaches the edge. The tiles of Melbourne take 28 ms on average, on a worker thread. While the button is held only a simple grid under the brush is drawn.
- **The workers read the cells while they build.** Today `CellMap` is constant, so nothing protects it. Each worker needs a copy of the cells of its tile with a border, made on the main thread before it starts. `tests/run.sh tsan` has to cover this.
- Everything that stands on the ground (trees, houses, roads, objects of the level) moves up or down with it, as part of the same edit.
- There is one ground and one deck above it, and all decks together lie in one rectangle. So bridges come after ordinary roads. Tunnels and caves are left out.

### Roads

Click points to draw a road. It snaps to junctions and to other roads, which are then split. The choice is one of a few kinds: lane, street, wide street, avenue with trams, one way or both.

- **The road shapes the land:** the ground under it is levelled across, with footways and kerbs, and slopes at the sides.
- **Changing roads empties the streets.** Cars, parking spaces, walkers and messages know lanes and links by number. So the traffic is removed, everything is laid out anew, and traffic comes back. As measured, that is short enough to do after every road. Jobs that are running end first.
- With several players the host says when it happens, and everybody lays out the same map. `worldSum` then compares the results. If they differ, the guest is told and leaves.
- Warnings: too steep, too tight a bend, junctions too close, a dead end, a part of the network that cannot be reached.
- Footpaths are drawn the same way, without cars. They replace the table in `WalkNet::buildMelbourne`.

### Buildings

- **Fill a block.** The areas between the roads are found, divided into lots and built up: choose a character (old town, offices, suburb, docks) and a seed. Without this a map of any size is too much work. `CityPlan` does it for New York's rectangular blocks; blocks of other shapes need a new way of dividing.
- **Draw a single house:** outline, height, use, colours. This is step 10 on another map.
- Landmarks come from Minecraft only. In the game something special can be made of the solids and ramps of a level.
- **What came from Minecraft can be taken away, not changed.** Its buildings are columns of blocks (`CellMap::stand` and `thin`), and nothing says where one ends. `Structure` (`city/05e_structures.inc`) follows them from the block under the cross to all that touch it side by side. Railings and the like go along for three cells, hedges do not. Ordinary buildings of the model are outlines (`MapHouse`) and go with all parts that share their number.
- **Limits:** buildings that touch are one structure. Whatever has more than 60,000 pieces is refused. In Melbourne nothing has; the largest are a complex of 334 x 292 m on the south bank and the railway at Flinders Street, so look at the outline before X. The ground below is paved, because the model has none there.

### What a map must have

The game cannot run without some things. A new map therefore begins with a small crossroads on level grass, and these can be moved but not removed:

- a home on dry land, and a loop of road that never ends;
- one hospital and one police station, for whoever is killed or arrested;
- one paint shop, because `nearSpray` and others expect at least one.

**Jobs:** New York's jobs and Melbourne's quests need their own places, so they are not offered on a new map. What is offered there are the jobs made in the editor. The normal rule holds for the rest: police, traffic, pickups and shifts work everywhere. Taxi and police shifts choose their goals from the roads; check that on a small map.

### From Minecraft

`tools/minecraft/convert.py` writes C++ today. `pack.py` can write a map file instead, and the program need not be built again. Roads can then be drawn in the editor rather than traced in `city.toml`.

What the editor still lacks for touching up such a map, and in which order it is to be built, is in [MAP_TOUCH_UP_PLAN.md](MAP_TOUCH_UP_PLAN.md). How its tools for land and blocks can be used outside the editor, and land be carried to other maps, is in [SHARED_TOOLS_PLAN.md](SHARED_TOOLS_PLAN.md).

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
| | **New maps** | | |
| **11** | One description for each city, and land from a file | Large | |
| **12** | An empty map, a copy of Melbourne, a map from Minecraft | Medium | 2, 11 |
| **13** | Shaping land | Large | 4, 12 |
| **14** | Drawing roads and footpaths | Large | 13 |
| **15** | Filling blocks with buildings | Large | 10, 14 |
| **16** | Making a map together | Medium | 8, 14 |

Steps 1 and 2 can run side by side. So can 3 and 4, once 2 is done, and 8 beside 6 and 7: an edit to a job travels like any other. Step 11 can begin at once, but touches many files: do it when few other branches are open.

**Built:** all steps, apart from what each of them lists as open. **Only people can finish these:**

- **Step 4:** the owner builds a skate spot, plays it, and loads it again the next day, in the Cocoa and the SDL build.
- **Step 7:** the owner makes a job of five stages.
- **Steps 8 and 16:** two people build a level, and a small map, on two computers.
- **Step 12:** Mini-Melbourne is converted to a file. That needs its Minecraft world.

**In a real window** the editor has been started on a Mac, on 2026-12-26: a level begun, a ramp put down, taken back, saved, and there again after the next start. The owner has also played a build of that day (2d26dd5) by hand. See [MERGE_PLAN.md](MERGE_PLAN.md#played-in-a-real-window-on-a-mac). That is less than the points above ask for.

### Still missing

Promised in this plan, but not in the code. Found on 2026-12-26 by comparing the two.

| What | Promised under | Now |
| --- | --- | --- |
| Moving the home, hospital, police station and paint shop of a map | [What a map must have](#what-a-map-must-have) | They only follow the ground up and down. The editor has no tool that moves them |
| Avenues with trams, and tram lines | [Roads](#roads) | The avenue of the editor has no tracks. The map file knows tracks and lines, but only a copy of Melbourne has them |
| Districts of a map | [A map file](#a-map-file) | The file knows them. On a new map all have the name of the map, and nothing in the editor changes that |
| Larger maps | [A map file](#a-map-file) | `freshMap` can make up to 1024 x 1024 m. The page LEVELS always makes 512 x 512 m |
| A copy of the level when a session starts | [Risks](#risks) | None is made. `LevelFiles::save` keeps an `.old` only of a file that somebody else has changed meanwhile |
| A list of the edits that do nothing any more | [Naming what the city generated](#naming-what-the-city-generated) | Only their number: "2 in vain" |

What else is open stands with each step.

How the editor looks, and which keys it shows, has a plan of its own: [EDITOR_INTERFACE_PLAN.md](EDITOR_INTERFACE_PLAN.md).

### 1. Permanent IDs

Turn the tables into lists as described above. Change `Places`, `Visitor`, drawing, saves and `SelfS`. No visible change.

**Done when** `tests/compare.sh` says `same`, old saves of both cities load with the same finds, and the network tests pass with the new message.

**Built.** The message is `MSG_TAKEN`.

### 2. Level files and additions

`src/city/06a_level.inc` for the list and its file, `TK_EDIT` tiles, exchanging a loaded tile, hiding props, and `--level <file>` to start with one. Edit the file by hand for now.

**Done when**

- a level written and read again is the same, and damaged files are refused, under the memory checker;
- a harness scene places, moves and removes 200 things around a moving player, and nothing is left behind in `W.cell`, `W.rcell` or the slots;
- somebody grinding a rail that is removed falls off without an error;
- `tests/compare.sh` says `same` without a level, and `tests/run.sh tsan` passes.

**Built.** Changing the list, with limits and undo, is in `src/city/09_level_edits.inc`, and the files are in `src/22b_levels.inc`. The scenes are `harness levels` and `harness build`.

### 3. Traffic

First the named questions for `who`, with no change. Then points 1 to 3 above.

**Done when** a scene in both cities, with a ramp in one lane, a box at a junction and a box beside a tram track, runs for five minutes: no car or tram overlaps an object, and cars still get through.

**Built,** in `src/16_traffic/10_placed_things.inc`. The scene is `harness placed`. Streets that are blocked from side to side came with step 9.

### 4. The editor

`src/23a_editor.inc`, with an entry in `tests/layers.py`: camera, pointer, palette, ghost, undo, warnings, saving, and the change between editing and playing. The rules for an edit (limits, IDs, undo) belong beside the list in `city`, so that the harness and the host can use them without a screen.

**Done when** the owner has built a small skate spot with it, played it, and loaded it again the next day. The tests hardly cover menus and do not cover the real window, so somebody has to play it, in the Cocoa and the SDL build.

**Built, but not done:** the skate spot above has not been reported yet. `harness editor` presses the keys of a player and looks at the result; with `LOOK=<folder>` it also saves pictures. Differences from the plan:

- Levels are begun, named and opened on the page LEVELS of the menus.
- Things lie level. They cannot be tilted to follow a slope.
- What was recorded is forgotten when somebody goes back to playing, as suggested above.

### 5. Pickups and tapes

The palette for things to find, the counter, and `Saves::file()` for levels.

**Done when** a scene finds two of three tapes in a level, deletes one of these, starts again and reads "1 of 2"; and the 60 of the city have not changed. Money and weapons from the level are not in the normal saved game, whose file is the same byte for byte.

**Built.** The scene is `harness finds`. The pickups and tapes of the city can be moved and hidden too. A tape of a level pays $100, and all of them $1000 more: these sums are a suggestion. Own stunt jumps came with step 9.

### 6. Changing the jobs that exist

1. Move all places out of the scripts into tables with names. No change: `tests/compare.sh` says `same`.
2. Let a level change what the table in [Jobs](#jobs) lists, and switch a job off.
3. The marks in the editor, and the check whether a job can still be done.

**Done when** `harness jobs` plays every job and quest to its end in a level that has moved each giver and at least one place of each job, and a wall on Murray's yard brings a warning that names his jobs.

**Built.** The scene is `harness moved`, in both cities; as in `harness jobs`, its bot skips stages that need skill. In the editor, 4 shows the marks and F opens the sheet of a job. Differences from the plan:

- **Who gives a job cannot be changed,** only where he stands: the scripts speak with him by name.
- Places that depend on the shape of the city, such as the flight deck and the bridge of THE LOT, cannot be moved.
- A stop of a quest that a level fixes is the same in every round. For COUNCIL APPROVED it chooses the nearest of the places to skate.
- A job that is closed counts as done for those that wait for it.
- The check looks at solid things of the level, water, the distance to a road, people who stand too close together, and jobs that wait for each other. It does not ask for a route.
- To sink or raise something, the keys are now G and H.

### 7. New jobs

First `say`, `go`, `car` and `drive`, which make a whole job. Then the other kinds, one for each commit, and "Play from this stage".

**Done when**

- the harness plays a job of every kind of stage, alone and with four players, to success and to failure;
- a job that needs another one is offered only after that, also after starting again;
- damaged jobs (a stage without a job, texts that are too long, 1000 stages) are refused;
- the owner has made a job of five stages in the editor, without touching the file.

**Built,** except the last point, which only the owner can do. All kinds came at once: they share most of their code. The scene is `harness made`, alone and with four players, in both cities. In the editor, 5 has the new job, its stages and their further places. A new stage goes to the end of the job; its sheet (F) can move it. SPACE on a stage tries the job from there. Details that the plan left open:

- **In the file** a job is `job`, each stage `stage … of <job> at <order>`, and each further place `stop … of <stage>`. They are edits of their own, so that two people can write one job. Taking away a job takes its stages along, as one step to undo.
- **A job that is running goes on as it began.** What somebody changes meanwhile counts from the next time.
- **A stage that lacks its places is left out,** and the editor says so.
- Several `say` stages in a row, spoken on the spot, become one conversation.
- A car of the job that is wrecked fails it only if a later stage needs that car.
- A job can wait for any jobs of the city and for four new ones. One that has been taken away cannot be waited for, and counts as done.
- What somebody has done is `level_jobs` in the saved game of that level.
- The check does not ask for a route yet, only for a road close by.

### 8. Editing together

The messages, locks, permission from the host, and undo by player. Take one thing after another: first guests who only watch, then guests who edit.

**Done when**

- a network test with a host and two guests makes 500 random edits with 5% loss, and all three have the same level at the end;
- a guest who joins in the middle has it too;
- two who reach for the same thing get one lock;
- damaged, excessive and forbidden requests change nothing;
- two people have built something together on two computers.

**Built,** except the last point, which needs two people. The rules are in `src/22a_session/02a_building.inc`, the scenes are `harness building` (the rules alone) and `harness builders` (a host and two guests, in `tests/net.sh`). To play: the host opens a level, then the city; on the page for playing with others he chooses the build mode, before or after he opens it: disabled, host only or everyone. A second row says whether the others may keep a copy. 0 changes between playing and building, for everybody; Y writes to the others. Details that the plan left open:

- An edit travels as its line of the level file. So the file and the network have the same limits, and a new kind of thing needs nothing in the network code.
- `MSG_EDITED` says how things are now, not what was done. Hearing it twice does no harm.
- A guest's change names the version he saw by a checksum of its line. If that has changed, he is told so.
- Undo is refused, too, when somebody has built on the thing, for example added a stage to a new job.
- A job that somebody holds a part of cannot be taken away.
- Whoever builds stands still, is safe, and the traffic is filled up around his eye instead of his body.
- Trying a job from one of its stages works with others in the city: he does it alone.
- The host keeps the level and writes it to disk ten seconds after somebody has changed it. While the map is being shaped too, both wait until nobody has done so for four seconds, but at most a minute: a copy of Melbourne takes 0.15 s to write. After a write that failed the next one comes about a minute later.
- A guest's money, weapons and tapes in a level are in his own saved game of that level, on his own computer. What he has in his normal game is not taken along.

### 9. Closed lanes and stunt jumps

**Done when** a wall across a street empties it within a minute instead of filling it, traffic elsewhere goes on, and the street fills again when the wall is gone. A recorded jump can be done again, and is counted for the level.

**Built.** Closed lanes are in `src/16_traffic/11_closed_lanes.inc`, the scenes `harness closed` and `harness leaps`, in both cities.

A lane is closed if at some place of it an ordinary car finds no room, not even over the part of the road beside it that drivers use to go round something. A lane is closed too if every way on at its end is closed, and so on backwards. After a change only the lanes near it are looked at again.

- **Cars already in it** change to an open lane, or else turn round into a lane that leads back, or back out across the junction. Nobody vanishes while a player sees them.
- **Who is wedged** between parked cars for more than ten seconds may brush past other vehicles by up to 20 cm, never past people or walls. Two side by side turn round one after the other. Who has turned round but stands beside a queue is let in like somebody who changes lanes. Backwards over a junction he goes at a red light too, once he has waited and nobody is about. The scene counts whoever ends up more than 20 cm in another car.
- **Drivers who wait for each other in a circle** (each stands behind the next) kept each other patient for ever, and the streets behind them filled up. With a level they now notice the circle and back up. It happens without a level too, but there traffic has to stay as it is.
- **Routes** (the line on the radar, drivers of missions, racers, the police) go round closed lanes. They are not forbidden but count as five minutes longer, so that there is still a way when everything is closed.
- **A jump is recorded by making it.** After a jump while trying the level, "The last jump" is the last thing of the tool Find, one press of Z after 3. A click makes it one of the level, where it was made; after that it can be moved, turned and made longer or shorter like other things. Setting a start and an end by hand would have meant guessing how far a car flies.

Differences from the plan, and what is open:

- The warning "This blocks the street" still looks at one thing at a time. Several things that close a street together do close it, but bring no warning.
- Wide vehicles do not count by themselves: where a car gets through and a bus does not, the bus waits until nobody looks.
- **It does not always work out.** When step 9 was built, the scene `harness closed` failed in 5 of 50 streets that were tried. In two, a player watches and the last car does not get out for good, because the queue beside it hardly moves (Melbourne 10, New York 4). In one, cars that turn round overlap others by slightly more than 20 cm (New York 33). In two, the street empties but has not filled again a while after it was opened (Melbourne 16 and 48). Only Melbourne 10 and 16 were looked into. **On 2026-12-26,** one run each of the release build: Melbourne 16 passes. Melbourne 10 and 35 fail "elsewhere traffic goes on", and seed 2 on a new map (`closed 2 0 0 fresh`) fails because a car appears 114 m away in view. New York 4, 33 and Melbourne 48 were not run again.
- In one full run under the memory checker, one car appeared and one vanished in view. Run alone, the scene passes. Why is not known: see [CLOSED_STREETS_RETEST.md](CLOSED_STREETS_RETEST.md), which is put off.
- A wedged car may put a wheel up to 80 cm over the kerb while it turns. Somebody should look whether that seems right.
- A jump is named JUMP 1, JUMP 2 and so on. Another name can only be written into the file.
- Where the city has a jump of its own at the same place, that one is counted first, and the one of the level the next time.
- A jump of a level pays $250, and all of them $1000 more: these sums are a suggestion.
- The check of the jobs does not warn about a place that only a closed street leads to.
- Of several who build together only the host can record a jump: a guest's computer does not work out his flight. The jumps of a level that a guest makes are kept in his own saved game of it.

### 10. Buildings

Edits to a `Lot` or `MelHouse`: outline, height, use, colour, or an empty lot. Near and distant tile are both built again. New York decides its lots by the number of the block, so find out first how to name one building there.

**Done when** a house in each city can be raised, replaced and removed, looks right from near and far, and is solid where it is seen.

**Built.** The rules are in `src/city/06b_houses.inc`, the keys of the editor in `src/22d_house_tool.inc`. The scene is `harness houses`, in both cities. In the editor, 5 has the buildings: a click takes one, Z and C change its kind, K and I its floors, U and O its depth, N and M its width, G and H its front, J and L its colour. X leaves an empty lot, and X there puts the building back. Details that the plan left open:

- A building is named by its block and its place in the plan that was made without any level; in Melbourne by its number in the model and which part of it. The place where it stands is kept beside that. A level for another version of the city then changes nothing there, and the editor counts it as "in vain".
- An edit is judged by itself, never beside other edits. So two neighbours share the ground between them half and half, and may grow no further, even if the other one is gone.
- 3471 of 5657 buildings in New York have room to grow, nearly all of them at the back, and 96 of 693 in Melbourne. All others can become smaller and higher.
- 22 buildings in New York and 101 in Melbourne cannot be changed. Something needs them (the home, spray shops, hospitals, police, tapes, pickups, places of jobs), or in Melbourne a landmark or another tower stands in them.
- Only ordinary blocks can be changed: no landmarks, no buildings at the edge of the map, and in Melbourne none of the made-up houses around the model.
- A parking lot or a building site can be replaced, but no new ones can be made. Open ground keeps its size.
- A level's own things do not move with a building. The editor warns when one stands there.

### 11. One description for each city

Without any change to be seen, in small commits:

1. Replace `melbourne()` by questions that say what they mean: `keepLeft()`, `cellLand()`, and tables that belong to the city. In the end only the choice of the city itself asks for its name.
2. Give the tables of places (home, hospitals, police, paint shops, districts, footpaths, tram lines) to a `struct CityDef`, one for each city.
3. Let `MelLand`, its nodes, roads and houses be filled from a file as well as from the program, and rename them, for they are no longer Melbourne's alone.

**Done when** `tests/compare.sh` says `same` in both cities; Melbourne written to a file and read again gives the same `worldSum` and the same comparison; and damaged files are refused under the memory checker.

**Built.** `CityDef` is in `src/city/00_city_def.inc`, the two cities in `01a_cities.inc`, the land in `00b_cell_map.inc`, the packing in `00a_packing.inc` and the file in `05c_map_file.inc`. The scene is `harness maps`; `MAP=1` plays any other scene on a Melbourne that comes from a file. Differences from the plan, and what it left open:

- The first line of a file has a checksum of all the rest. So a file cannot be changed with a text editor, but any damage is noticed. The limits hold all the same, for a file whose checksum fits.
- Melbourne takes 572 KB: 91 KB of text, and 481 KB of cells, where zlib needs 443 KB.
- Nodes, roads and houses have permanent numbers, from one counter (`next`). A road names its junctions by them.
- A road that is too short for its junctions, or that folds back, is refused by laying its lanes on trial.
- Pickups, tapes, stunt jumps and trick spots are not part of a map. On a map of one's own they come from the level.
- Jobs and quests still ask `melbourne()`: they belong to one of the two cities, and `CityDef` says which has them (`jobs`, `quests`). Most of `18_missions` takes everything that is not Melbourne for New York, so step 12 has to switch the jobs off on a map of one's own.
- Lanes and signals go to the right side of the road if the map says `drive right`. Trams still keep left there.
- Nothing protects the cells from being changed while others read them. That is step 13.

### 12. Beginning a map

The page for choosing and creating maps, the packing, and `pack.py` writing map files.

**Done when** `play`, `drive`, `chase` and `party` of the harness run on an empty map for a minute each, a copy of Melbourne plays like Melbourne, and Mini-Melbourne converted to a file does too.

**Built.** `MapFiles`, and starting with a level on a map, are in `src/22b_levels.inc`, the rows of the page LEVELS in `src/23_front.inc`, and the converter in `tools/minecraft/mapfile.py`. The scene is `harness own`; the last word `fresh` plays any other scene on a new map. `play`, `drive`, `chase` and `party` run on one for a minute each, and so do a taxi and a police shift. When this was built, a copy of Melbourne had the same people and traffic around the driver in `drive 7 60` as Melbourne. Since Melbourne has car-free streets and dressed lanes that is no longer so: on a copy, Swanston Street and the Mall have cars, and the lanes behind the houses are plain walls with windows and graffiti.

- A level says `city <16 hex digits>` for its map. What a level cannot do there: change jobs, pickups and tapes of the two cities, because there are none.
- When the map is missing or damaged, the game begins in the normal city and says why.
- A map begins with the name of the level that is begun with it. Nothing changes the name of a map later, or deletes a map.
- A copy is made from the file, so it has only what was saved.
- A map that says nothing about flights gets two for the title, around home.
- A fare on a small map goes to one of its farther streets: nothing there is as far away as fares go in the cities.

Open:

- **Mini-Melbourne has not been converted to a file.** Its world is not in the repository. A small generated world went through all rules and was played. Signals follow the rule of the editor there, tram lines, districts and marks are missing, and materials have to be those of `blocks.toml`.
- With eight players on a fresh map (`hunted 5 30 8 fresh`) the police do not get to everybody in time: cars appear only where nobody looks, and there is hardly such a place. This is still so after step 16.
- Shaping a map in a real window has only been tried by the owner, by hand.

### 13. Shaping land

**Done when** 1000 random strokes of the brush, while a player drives across them, leave no gap between tiles, nobody under the ground, and no complaint from `tsan`; and undo gives back the same cells.

**Built.** What a stroke does to the cells is in `src/city/05d_shaping.inc`, changing the map while the game runs in `src/21b_map_room.inc`, the tools of the editor in `src/22e_map_tool.inc`. The scenes are `harness shaping` (the cells alone), `harness reshape` (1000 strokes while a player rides across them) and `harness shapekeys` (the keys). In the editor, 5 has the land, 6 the roads and 7 the blocks, if the level lies on a map of its own.

- A map is made of the land that the brush left, and roads on top of it. The cells of the game are worked out from both. So a road stays a road whatever the land below does, and leaves no trace when it goes.
- A step waits until no other thread reads the cells. In the scene the slowest took about 30 ms, and the longest wait was under three seconds.
- Whoever stands, drives or lies on the ground is lifted with it, and so are the things of the level.
- After a change of roads everybody in traffic is gone for a moment and the streets fill again.
- Undo takes back changes of the map and of the level in the order in which they were made.
- For a moment after a change, half a street can be missing in the picture, until its tile is built again.

**Water** (`harness water`):

- `CellMap::pool` holds how high the water of a cell stands, in steps of 1/160 m. `AS_BEFORE` means the old rule, 0.8 m over the bed or 2.2 m below zero in a river. Maps that have only such water are written as before, byte for byte; others get a line `water` in the file.
- Water is at least 0.3 m deep, and no brush makes it less. `src/city/05h_water.inc` finds a whole pond, up to 40,000 cells, to take it away or to change its height.
- `Kit::melWaters` in `05_world/46g_melbourne_waters.inc` draws it, with a sheet wherever it falls. Ponds and rivers that came with a map look as before.
- A road over water becomes a bridge. One that ends in it, no higher than the surface, gets a dam.
- Water less than 0.5 m deep is a ford: cars and motorcycles get through, more slowly.
- Puddles are a bit in the cover of a cell, 64. Programs from before refuse a map that has any. Bit 32 is taken: the converter sets it below decks. `gLying`, in `05h_puddles.inc`, is made from it: the shaders draw puddles after it, and steps, boards and tyres ask it. In water the same bit means clear, so the deck of a bridge over water cannot have puddles.

### 14. Drawing roads and footpaths

Level roads first, then slopes, then bridges.

**Done when** the harness draws 50 random networks of roads, traffic runs on each for a minute without cars that overlap or stand still for good, walkers cross at the crossings, and a road can be removed while somebody drives on it.

**Built,** in the same files. There are four kinds of road and a footpath. A line is drawn click by click; roads that cross get a junction, and those that end get a turning circle. A road that is too steep, too tight or too close to another is refused with the reason. More than 3 m of air under it, or water, makes a bridge. The scene is `harness networks`: in 50 networks, a minute each, cars drove 1027 km, ten pairs of cars met, and nobody stood for good. Melbourne, measured in the same way, had 11 pairs in 1889 km.

Since then a road can have heights of its own, and pass over or under another one: steps 5 and 6 of [the plan for shapes](SHAPE_BUILDINGS_PLAN.md#step-5-one-road-over-another-a-trial).

### 15. Filling blocks

**Done when** the blocks of 50 random networks are filled, with no house on a road or in another house, a door on a street for each, and the same result from the same seed.

**Built,** in the same files; `harness shaping` checks it. A click in a block that is closed by roads fills it with one of four characters, another click takes the houses away again. Houses of a map belong to the map: the page for buildings (step 10) works only in the two cities.

### 16. Making a map together

The host's order holds, as in step 8. A stroke of the brush is sent as a stroke, not as cells. Roads and land are locked by area, not by object. Whoever joins gets the map, then the level.

**Done when** a network test with three editors ends with the same cells, roads and `worldSum` for all, and two people have made a small map on two computers.

**Built,** except the last point. The scene is `harness town` in `tests/net.sh`: a host and two guests change land, roads, houses and things at the same time, one of them comes in the middle, one has his land spoilt on purpose, and five packets in a hundred are lost.

- **Who has no copy of the map** is sent its file when he joins. His program then starts again with it. The file lies in `visit`, not among his own maps, and the next visit replaces it.
- **A change is sent as a step,** and everybody does the same steps in the same order. When it has been quiet for a moment, the host says what the map has to add up to. Whoever has something else asks for all of it.
- **Where somebody has just worked,** nobody else can for four seconds.
- **When somebody joins, nobody can take back earlier changes of the map.** The newcomer does not know them. Things of the level can still be taken back.
- A map of more than 6 MB cannot be opened to others.
- A guest can save a copy: the level, with the map as it is then.

### 17. Shapes

Building what no ready-made piece can be: a dome, a stand with a curved front, a roof.

**Done when** a dome like the one of Flinders Street Station has been built with the keys of a player, is one object that can be put down again, and can be walked over and skated down.

**Built.** `harness dome` does exactly that. The model is in `src/city/05f_shapes.inc`, the keys in `src/22h_shape_tool.inc`.

- **A shape is one line of the file:** an outline of up to 16 corners, whose sides can be curved, or a circle; and a profile of up to 6 points that says how wide it is at which height. A material and a colour.
- **Extruding** is pulling a side or the top. A step on the top is a profile with two more points.
- **Merging** makes one object out of several shapes. It does not melt them together: every part can still be changed.
- **An object is stored once,** however many copies there are. It is also kept as a small file in `objects`, beside `levels`. Taking one of those copies it into the level, so a level that is passed on needs no other file.
- **Limits:** 2000 solids in a tile of 64 m, 1500 shapes in a level, 30 parts in an object.
- **Blocks of a map** can be cut and painted (tool 7). Those are steps of the map, like a stroke of the brush.

- **A lock** (`;`) is the word `locked` at the end of the line of a shape that stands alone, or of a copy. A version of the game from before the lock refuses a level that has one. The host refuses every change of what is locked, also a part of its object. The rule is `Level::shut`, and `Workshop` asks it. Putting a lock on or taking it off is a change alone: together with another one it is refused. Undo and redo do not touch what is locked now: such a step is forgotten, like one of something that somebody else has changed since. Only shaping the land under it still lifts and lowers what is locked. The scene is `harness lock`.
- **The texture** of a shape has a size (0.1 to 10 times), a shift (up to 40 m) and a turn in degrees, for all sides or for one. They are lines of their own after the shape: `skin of 1000 all size 0.500 shift 0.250 -1.000 turn 45`, or `0`, `1`, … `top` and `under` instead of `all`. A shape without any is written as before. A version of the game from before them shows the shape with the usual texture and keeps the lines when it saves. 2500 such lines in a level at most. The scene is `harness texture`.
- **Fronts of the city** stand on flat upright sides of a shape, a line for each: `front of 1000 0 shop at 1.000 wide 6.000 high 4.300 sign 17 form timber look 5 trim c8bba0`. `at` is counted from the left end of the side, seen from outside. Which name `sign` stands for depends on the city. 24 on a shape, 96 in a tile of 64 m, and with the textures 2500 lines in a level. A version of the game from before them shows a bare wall and keeps the lines when it saves. The scene is `harness fronts`.
- **Rows of windows and the edge of the roof** belong to a flat upright side as well, one line for a side: `above of 1000 0 tenement from 4.300 floor 3.400 windows arched roof brackets look 3 wall 9c5b45 trim c8b8a0`. Below `from` the wall of the shape is seen, or its fronts. Each such side counts as one front among the 96 of a tile. A shape that was dressed like a building is nothing but such lines; that it was done in one go is not kept. A version from before them shows the bare shape and keeps the lines. The scene is `harness walls`.

What it cannot do: holes in a shape, something hollow, and an underside that leans, which is solid down to its lowest edge.

### 18. What makes a place alive

**Built.** The scene is `harness ambient`. The tool Ambient stands before the scene on the rail.

- **Effects:** steam, smoke, a fountain, an open hydrant, falling leaves and light, with strength, radius, direction or colour. Steam, hydrants and fountains of the city can be switched off and changed.
- **Living things:** pigeons, and people who talk, wait, watch, take pictures or dance. They are the birds and people that there are, not more of them.
- **Parked cars** of every kind. Whoever sits in one keeps it when the edit is moved or taken away.
- **Sounds,** and areas where the streets are **busier or quieter,** from empty to four times as many people. Cars become twice as many at most.
- **Hours.** Each has an hour when it begins (N and M) and one when it ends (SHIFT with N and M). With the tool in hand the effects show at any hour.
- **Limits of a level:** 200 in all and 16 in a tile, of these 24 people, 12 flocks, 40 cars, 40 lights and 20 areas.
- **Not there:** musicians who are heard, smoke of food carts and light of lamps that can be switched off, and hours finer than a full one.

## Risks

| Risk | Answer |
| --- | --- |
| Conflicts with further work on several players, although what existed on 2026-12-25 is included here: `17_places.inc`, `18_missions/`, `22a_session/` and `24_game.inc` are busy files | Do steps 1 and 6 in one go each, when no other branch has changes to those files. Look at `git worktree list` first |
| A later version of the game moves what a level has hidden | The edit does nothing and is listed as lost. The first line of the file has a version |
| Too many things in one place | Limits by tile and level, measured in step 2 |
| Hidden tiles in Melbourne take up to 0.2 s | The old tile stays until the new one is there |
| Damaged or hostile levels | The same limits for files and messages, tested with rubbish |
| An edit makes a job impossible | The check and its warning, "Play from this stage", and switching the job off |
| Kinds of stages grow into a language | New kinds only when a level needs one. No conditions |
| New maps are a project of their own, larger than the levels | Decide again after step 5, and after step 12, which already makes Minecraft maps playable |
| Traffic goes wrong on roads nobody has tried: sharp angles, short pieces, six roads at one junction | The editor allows only what step 14 has tested, and warns about the rest |
| A map is dull or slow to make | Filling blocks, and beginning from a copy or from Minecraft |
| Step 11 collides with everybody's work | Small commits, merged at once |
| Somebody ruins a level | Permission from the host, and undo. The copy of the file when a session starts is [still missing](#still-missing) |

## Later

- **Changing the land and the roads of New York.** It has no cells, so this means converting it first. In Melbourne it works by way of a copy.
- **Tunnels, more than one deck,** and landmarks made in the game.
- **Rewriting the existing jobs as stages.** Only if it is ever worth it: they do things no list of stages can.
- **Passing levels and maps on** over the internet.
