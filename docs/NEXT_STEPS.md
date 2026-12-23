# Next steps

Stages 0 and 1 of the [plan](REARCHITECTURE.md) are done. These are the tasks for stage 2, written so that each can be picked up on its own. Read [CONTRIBUTING.md](../CONTRIBUTING.md) first.

**For every task:** one small change per commit, and `tests/compare.sh` must report no difference unless the task says otherwise.

## Decide before starting stage 2

**Will you keep taking updates from upstream's single file?** Up to now that is still possible: the joined source differs from the original only in 15 comment lines. Stage 2 changes the code itself, so every later upstream update would have to be merged by hand. Ask OminousIndustries whether more updates are coming and whether they will share their own source parts.

## Order

| Task | Size | Needs |
| --- | --- | --- |
| 1. Move misplaced code | Small | |
| 2. Remove unused code, fix `fov` | Small | |
| 3. Give the player's state one owner | Medium | |
| 4. Stop gameplay from depending on replays and cameras | Medium | 1 |
| 5. Separate simulation from drawing | Large | 1 |
| 6. Give each layer a header | Medium | 1, 5 |
| 7. Check dependencies automatically | Small | 6 |

Tasks 1 to 3 are worth doing even if you stop there.

## 1. Move misplaced code

These parts are in a folder that does not describe them:

| Part | Contains | Belongs with |
| --- | --- | --- |
| `14_player/10_…` to `17_…` | What the police and gangsters do | Police |
| `14_player/18_skater_pose.inc` | `Skater::animate` | Skating |
| `14_player/19_harbour.inc`, `20_parked_lots.inc` | Boats, parked lots | The world |
| `15_replay/07_…` to `09_…` | Cars hitting people, bike tricks, stunt rewards: all gameplay | A section of their own |
| `11_street_life/15_traffic_state.inc` | `struct Traffic` | Traffic |
| `07_vehicles/16_…` to `19_…`, `25_…`, `26_…` | `Snap`, `Hero`, effects, messages, limp bodies, poses | Sections of their own |

**Keep the order of the text.** These functions stand where they do because they use things defined before them. So do not move the police functions up into `12_police.inc`. Give them a new section file and include it from `gridlock.cpp` at the same point.

`Police::tyres` (`14_player/16_tyre_punctures.inc`) is a rule for every vehicle, not only for the police. Moving it out of `Police` changes code, so do that in its own commit.

**Done when** `tests/compare.sh` says the compiled programs are identical, and comments that name moved files are correct.

## 2. Remove unused code, fix `fov`

Items C2 and C6 in [FINDINGS.md](FINDINGS.md). The bribe pickup (`17_places.inc`, `case PU_BRIBE`) repeats what the unused `Police::bribe` does; decide which one stays.

**Done when** the scenes compare as the same. The programs themselves will differ.

## 3. Give the player's state one owner

Anything may change `hero` today. There are 59 direct assignments outside the player's own parts:

| Where | Count | Mostly |
| --- | --- | --- |
| `18_missions/` | 21 | Wanted level, health, money, position |
| `17_places.inc` | 12 | Money, health, weapons, armour |
| `23_front.inc` | 12 | Restoring a saved game |
| `24_game.inc` | 6 | Position after a fault, look direction |
| Police, stunts | 8 | Wanted level, being caught, rewards |

Replace them with named functions, a few at a time. Suggested groups: money (`earn`, `spend`), health and armour, weapons, wanted level (belongs to the police), moving the player, and restoring a save. Reading `hero` directly stays allowed.

Do not invent a general setter for each field; that would hide the problem rather than fix it. Watch for places where the order of two assignments matters.

To find them:

```sh
grep -rnE '\bhero\.\w+(\[[^]]*\])? *(=[^=]|\+=|-=|\*=|\+\+|--)' src | grep -v 'src/14_player/0'
```

The count is from that search. It misses changes made through a reference or a function call.

**Done when** the search finds nothing outside the owner, and the scenes compare as the same.

## 4. Stop gameplay from depending on replays and cameras

| Where | What it does | Why it matters |
| --- | --- | --- |
| `15_replay/07_cars_against_people.inc`, `16_traffic/03_traffic_tick.inc` | Look up where people stood in the last **recorded** picture | The game cannot run without the recorder |
| `Traffic::seen`, `16_traffic/02_population.inc` | Uses the camera's position to decide where cars may appear | Traffic depends on where you look; with two players there is no single camera |
| `18_missions/`, `17_places.inc` | Turn the camera directly (`mcam.yaw`, `cam.yaw`) | Gameplay reaches up into presentation |
| `18_missions/07_job_scripts.inc`, `17_places.inc` | Set the replay range themselves | The same |

Give the simulation its own copy of the last tick's positions, pass the viewer's position in as a value, and turn the camera and replay requests into messages like those in `gEvents` or `gDash`.

**Done when** `recd`, `replay`, `cam` and `mcam` do not appear in simulation files, and the scenes compare as the same.

## 5. Separate simulation from drawing

The draw functions already work mainly from `Snap`, but they sit inside the same structs as the rules. Move them out one struct at a time, easiest first:

1. `Player`: `makeGuns`, `draw`, `sight` (`14_player/09_player_drawing.inc`)
2. `Police::draw` (`14_player/17_police_tick_and_drawing.inc`)
3. `Garage::draw` (`09_crash/13_vehicle_drawing.inc`)
4. `Places::draw` (`17_places.inc`), and the drawing in `Missions` and its cast
5. `Life::draw` (`11_street_life/14_crowd_tick_and_drawing.inc`)

Traps:

- **`bikeWrite` changes state while writing a snapshot** (`09_crash/11_bike_tick_and_snapshot.inc`). It also runs from `bikeSnap`, so calling it more or less often changes the result.
- **Poses are used by the simulation too:** the player's snapshot calls `riderSkel` from `09_crash/12_riders.inc`. Separate the poses from the drawing there first.
- **`tearOff` takes the size of a broken part from drawing data** (`carArt`, `09_crash/03_wreckage.inc`).
- **`Fx` does both jobs** (`07_vehicles/18_particle_effects.inc`): `sim` writes into the renderer's puddles and `emitQuads` empties its own list.

**Done when** no simulation file mentions the renderer `R`, and the scenes compare as the same.

## 6. Give each layer a header

Start with `core`, then `city`, then `snapshot`. A header lists what a layer offers; code that uses the layer should need nothing else from it.

Look first at functions that other systems borrow from `Kit`: `furnish`, `plan`, `kerbSpots` and `signalHeads`. Traffic and the city plan use them. They describe the city rather than draw it, so they belong in `city`.

**Done when** each of the three layers has a header and the scenes compare as the same.

## 7. Check dependencies automatically

Add a script to `tests/` that lists which layer each file is in and fails when a file uses the globals of a layer above it. A text search is enough, but skip comments and local variables: `R`, `W`, `front` and `cam` are also ordinary names.

**Done when** it passes, runs from `tests/run.sh`, and fails on a deliberately added violation.

## Keeping the long-term goals possible

New levels, multiplayer and other operating systems are goals, **not current work**. While doing the tasks above, avoid making them harder.

### New or different levels

City-specific facts are spread over:

- `src/04_map.inc`: the street grid, coastlines, bridge, park and New Jersey, as constants and formulas
- `src/05_world/`: parts 19 to 47 are nearly all particular places; parts 02 to 18 are mostly general city building
- `src/02_render/11_mirror_and_buffers.inc`: water heights chosen by map position
- `src/18_missions/03_job_list.inc`, `src/18_missions/08_side_work.inc` and `src/17_places.inc`: positions of jobs, routes and pickups

**For now:** do not add map positions to general code. Keep them in tables near the ones above. A sensible first experiment, when the time comes, is new jobs in the existing city, then a small test map.

### Other operating systems

Direct use of macOS is limited to `03_text.inc` (lettering and drawing), `08_audio/11_mixer.inc` and `08_audio/13_sound_diary_and_output.inc` (sound output), `22_saves.inc` (home folder), `24_game.inc` (window, keys, clock), `19_ink.inc`, and a few drawing calls in `04_map.inc` and five painting parts of `05_world/`.

**For now:** do not add macOS calls anywhere else. Draw through `Paint`. `Mixer::render` already takes plain buffers; keep it that way.

### Multiplayer

It needs one state object instead of globals, no single `hero`, and tasks 3 to 5 finished.

**For now:** pass the player or vehicle into new functions instead of reading `hero` inside them, when that is just as easy. Do not assume two computers will calculate the same result; that has only been shown for one machine.
