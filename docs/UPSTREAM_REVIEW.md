# Review of the original repository

Looked at on 27 December 2026: [OminousIndustries/gridlock-02](https://github.com/OminousIndustries/gridlock-02), compared with this fork at a023143.

**Begin the next review here:** upstream `main` at **844c4c4** (23 December 2026), pull requests up to **20**, issues up to **19**.

| Pull request | Last commit seen |
| --- | --- |
| 1, 3, 4, 5 | dacb8be, 74092ed, c653e40, da6e0ac |
| 7, 8, 11, 12 | bcee06b, f338f56, 6f9a4a8, 765e6e4 |
| 13, 14, 16 | b95b0cc, 7963e14, 01661b9 |
| 17, 18, 20 | a467106, 8451d75, f638f8a |

## What is new

- **Upstream `main` has not moved** since our merge base. There are no other branches and no releases. No pull request has been merged.
- **New since our last review** (90fba3b, 26 December, 10:07 in Melbourne): pull request 20 and issue 19. Neither gives us anything to take.
- **No commits have been added** to the older pull requests since then. The last ones, to 4 and 5, are from 24 December. [CONTRIBUTORS.md](CONTRIBUTORS.md) does not say which commits were read, nor why "nothing used so far", so this page gives a verdict on the older gameplay pull requests too.
- That second look found **small corrections inside pull requests 4 and 5 for faults that we still have**.

Everything here comes from reading. No code from a pull request was built or run, no fault was reproduced in our game, and no game code was changed.

## Summary

| Item | Verdict | Effort | Reason |
| --- | --- | --- | --- |
| Paint pattern slides over moving cars (4, ea9c562) | **Take now** | Small | We have the fault; one shader line |
| Police answer a call with a wrecked car (5, part of 3ef1a17) | **Take now**, written anew | Small | We have the fault; it can hold up later calls |
| Old fires and calls survive loading a game (5, rest of 3ef1a17) | **Take after changes** | Small to medium | We clear neither; needs care with several players |
| Four more grabs, switch tricks by name (11) | **Take after changes** | Small | Good value; the money part is not made for several players |
| Rounded corners without texture area, backpack finish (4, 80770d8; 5, 5546832) | **Take after changes** | Small | Same code here; whether anybody sees it is not known |
| Less work when tiles load and unload (4, 02d47cb) | **Idea only** | Small to medium | Same waste here, but our loader is different; measure first |
| Courier job (11, 13) | **Idea only** | Medium | Fits our job system better than its own code does |
| Seasons, nose manual, high contrast (13) | **Idea only** | Small to medium | Good ideas, incomplete code |
| Photo mode for cars (4, d26d578) | **Idea only** | Medium | Attractive, but freezing the picture needs rules for several players |
| Exact trick points at huge scores (4, 956ad0a) | **Wait** | Small | We have the fault, but only far beyond normal scores |
| Hidden walls worked out on another thread (4, 7e9fea9) | **Wait** | Medium | No figures; new thread risks |
| Faces and gestures (5) | **Wait** | Large | Best-looking part of 5, but about 3,400 lines |
| New car models (4) | **Wait** | Large | About 3,000 lines, real brands, vehicle numbers have to be converted |
| Walls and houses that break (5) | **Decline** for now | Large | Conflicts with levels, tile loading and the network |
| Rooms, gear shop, daily challenge (13) | **Decline** the code | Medium | Built for one player in New York, with known faults |
| Phone with ten apps (7) | **Decline** | Large | 9,000 lines beside the game |
| First-person edition with Metal (14) | **Decline** | Large | A second copy of the whole game |
| HDR picture and adaptive resolution (4, 5) | **Decline** | Large | Tied to its own Windows and Linux windows |
| Jets that can be flown (issue 19) | **Decline** for now | Large | A wish without code |

## The licence comes first

Upstream added the Unlicense on 23 December 2026. Pull requests 4, 5, 7, 11, 13 and 14 all start from 145bb97, which is older, and contain no licence for the whole game. In what I read, none of these authors says that their work is under the Unlicense. Pull request 14 says plainly that only four files are under MIT and that the rest keeps its own terms.

For small corrections this matters little if we write them anew and name the author. **Before taking larger parts, such as faces, cars or the courier job, ask the author.** That is for the owner to do.

## Take now

### Paint that slides over the car

[Pull request 4](https://github.com/OminousIndustries/gridlock-02/pull/4), commit ea9c562, donpimponnousacondom-afk, 22 December, open. 3 lines added, 1 removed.

- **Fault, confirmed in our code:** `src/02_render/02_scene_shaders.inc:545` takes the light and dark pattern of car paint from the place in the world (`vP.xz`), not from the place on the car. The pattern, up to 8 % in brightness, therefore stays with the street while the car drives through it.
- **Correction:** take it from `b` (`vB`), which is already there in the same line.
- **Affects:** the picture only. No saves, network or determinism.
- **To do:** change the one expression, then look at a moving car on a Mac and on one OpenGL ES device.
- **Leave out** commit 1372ff1, which goes on to change the colours of paint.

### Police answer with a wrecked car

[Pull request 5](https://github.com/OminousIndustries/gridlock-02/pull/5), part of commit 3ef1a17, same author, 23 December, open. The whole commit: 50 lines added, 18 removed.

- **Fault, confirmed by reading:** `Police::answer` (`src/14a_police_actions/05_dispatch.inc:137`) picks any car on patrol without asking whether it still runs. It then switches the siren on and gives it the task `ANSWER`.
- **Why it matters:** the step for a dead car (`04_cars.inc:206`) returns early and never ends that task. While it lasts, `answer` returns at its first lines, so **no other call is answered** until the wreck is more than 70 m away and out of sight.
- **To do:** pass over cars that are wrecked, below a tenth of their health, or no longer the same car (`gen`), both when choosing and when asking whether somebody is on the way. `Police::adopt` should ask too.
- **Affects:** behaviour of the simulation, so `play` and `chase` may run differently. Nothing new is sent or saved.
- Run `tests/run.sh` and `tests/run.sh asan`.

## Take after changes

### Fires and calls left over when a game is loaded

[Pull request 5](https://github.com/OminousIndustries/gridlock-02/pull/5), rest of commit 3ef1a17.

- **What ours does:** `Saves::apply` (`src/23_front.inc:1479`) clears the police, jobs and picks. It touches neither `life.calls` nor the cars that already burn (`fireT`, `burn`, `blame`). A car that caught fire before the load can still explode afterwards.
- **How likely:** the author reports it with a police car burning on the title page. I did not reproduce it here.
- **Changes needed:** clear the calls and put fires out in `apply`, for the host only. The commit also relies on parts of its own destruction code (`havoc`, `fatalBy`) that we do not have. Check loading while others are in the city.
- **Files:** `src/23_front.inc`, `src/09_crash/06_damage.inc`, `src/07_vehicles/03_vehicle_state.inc`. A new test scene would be worth having.

### Four more grabs, and switch tricks by name

[Pull request 11](https://github.com/OminousIndustries/gridlock-02/pull/11), NanoBotAgent, 23 December, open. 167 lines added, 13 removed, with leaves, a courier job and style money. The fixes to it are in pull request 13.

- **For players:** with W or S held, N and M become Nosegrab, Tailgrab, Crail Grab and Stalefish. Tricks ridden switch are called that and pay 10 % more. We show the badge "SWITCH" but do neither.
- **Quality:** short and readable. The author says that the grabs and the courier job could not be tried in play. The poses are those of the two old grabs, so four new names look like two.
- **Take from 13 as well:** switch counts only on the board. In 11 alone, a near miss in a car could be "switch".
- **Changes needed:** the money for style goes through one global, `gStylePay`. It has to belong to `Skater`, one for each player.
- **Affects:** scores and trick challenges become 10 % easier when riding switch. No saves. `02_likeness.inc` has no field for the kind of grab; if new poses are made that others should see, check how they get there and raise `NET_VERSION` if anything is added.
- **Files:** `src/13_skating.inc`, `src/14b_skater_pose.inc`, `src/20_hud.inc`; for the money also `src/18_missions/` and `src/15a_stunts/02_bike_tricks.inc`.
- **Leaves:** decline. The text says that nothing in the game made any. That is wrong: `src/07a_effects.inc:410` drops them at the skate plaza, and levels can have them too.

### Two small faults in models

- **Corners without texture area** (pull requests 4 and 5, 80770d8, 7 lines): each corner of a rounded box and each end of a tube has the same texture place at all its points. Ours is the same in `src/02_render/01_mesh_builder.inc:135` and `:250`, and in `src/06_people/03_limbs_and_cloth.inc:71`. Whether it shows on a graphics card that we use is not known. `tests/looks_new_york.txt` may need to be written anew.
- **Backpack with the shine of something else** (pull request 5, 5546832, 2 lines): before the backpack is drawn, glow and metal are not reset (`src/06_people/04_person_drawing.inc:687`), so it can take them from what was drawn last. The hand bag, which the commit also mentions, is set correctly in ours.

Take both only after comparing pictures from before and after.

## Take the idea only

### Less work when tiles come and go

[Pull request 4](https://github.com/OminousIndustries/gridlock-02/pull/4), commit 02d47cb. 60 lines added, 45 removed. No measurements are given.

Three things that ours also does:

- `World::drop` (`src/05_world/48_world_streaming.inc:290`) cleans the same cell again for every solid in it.
- `World::stream` wakes all workers in every frame, even with nothing to do (line 598).
- `cook` (`src/02_render/06_gpu_meshes.inc:192`) copies the full list of triangles and works out the same marks again for every level of detail.

The third gives the same result with less work and can be written in a few lines. The other two touch code that exchanges tiles for levels and waits for several players, so the commit itself does not fit. **Measure first**, then run `tests/run.sh tsan`. Wait until the work on `05d_shaping.inc` and the shapes is in.

### Courier job

From pull requests 11 and 13. Collect a parcel by bicycle, deliver it against the clock, and lose pay for falls. A good job that uses streets we have.

- As written it is a sixth side job at a fixed place in New York. Ours have numbers after `TRICKS` already (`QUEST`, `MADE`), jobs can be shared, and there are other cities.
- **Better:** add it to `src/18_missions/08_side_work.inc`, with its depot in `src/city/05a_job_places.inc`, so that Melbourne and maps of one's own can have one.
- Raise `NET_VERSION` for a new job number. Nothing in the save is needed unless streaks are kept.

### From pull request 13

[Pull request 13](https://github.com/OminousIndustries/gridlock-02/pull/13), NanoBotAgent, 23 December, open. 703 lines added, 47 removed, including all of 11.

- **Nose manual on the board:** small, and our BMX has one. Write it for `src/13_skating.inc`.
- **High contrast for the display:** useful for people who see poorly. The code only makes outlines heavier; it deserves a proper setting.
- **Seasons:** only the falling particles change. Trees and ground stay as they are, and "leaf fall: none" does not switch everything off. A real winter is a project of its own, and the season would have to come from the host.
- **Grip in the wet:** changes how the board handles for everybody. A matter of taste, so for the owner.

### Photo mode for cars

[Pull request 4](https://github.com/OminousIndustries/gridlock-02/pull/4), commit d26d578. 105 lines added, 3 removed. Freezes the picture, lets the camera go round the car, with three lenses. Independent of the new cars. With several players the city cannot stop for one of them, so the frozen moment would have to come from the replay. The way the camera keeps clear of walls is worth reading.

## Wait

- **Exact points at huge scores** (4, 956ad0a, 13 lines added, 7 removed). Ours keeps the score at the start of a challenge in a `float` (`src/18_missions/07_job_scripts.inc:31` and `:53`, `08_side_work.inc:437`, `08a_melbourne_scripts.inc:593`, `08b_made_jobs.inc:411`). Above about 16.8 million points it is no longer exact, by a point or two at first. Correct it when somebody works there anyway.
- **Hidden walls on another thread** (4, 7e9fea9, 77 lines added, 5 removed). Sound idea, no figures. Ours changes tiles while the game runs, so it would need checks with `tsan`. Only if a measurement shows that `hang` costs much.
- **Faces and gestures** (5, mainly 5c40fbd and 9bd1656, about 3,400 lines added). The author describes many checks. It replaces much of `src/06_people/`, costs drawing time that has to be measured on phones, and would need the author's agreement.
- **New cars** (4, mainly 483c622, about 3,000 lines added). Five Hondas under their real names, with outlines made in Blender and dimensions from Honda's publications.
  - They stand in the middle of the list of vehicles, before the motorcycles. The author converts the numbers in saves (`codeOf`, `kindOf`), so old games keep their vehicles. We would need the same. Our levels store names (`CAR_KEY`), so they are not affected.
  - `NET_VERSION` would go up. The rule that only Hondas are red should not come along.
  - Real brands are a question for the owner.

## Decline

- **Houses that break** (5, 33519f0 and followers, more than 4,300 lines added). The most impressive of all: holes that one can walk through, houses that fall, and it is saved. The author reports 2,334 passed checks. But it cuts the finished tiles that our levels, decals, homes and shapes are built on, `NET_VERSION` and the save would both change, and the roads and shapes now being worked on touch the same code. Think of it again when the editor is finished, as a design of our own.
- **Rooms, gear shop, daily challenge** (13). The rooms float at fixed places over the Hudson, and one global says who is inside, so it works for one player in New York only. The price in the shop is read from memory that has been freed already. Sleeping past midnight does not bring a new challenge. The rooms were never walked through, as the author says. Our editor can build homes, so rooms are better made with that.
- **Phone** ([7](https://github.com/OminousIndustries/gridlock-02/pull/7), 23 December, open, 9,260 lines added). Well made, with ten apps, but it is a second program inside the game, with files of its own and names that play on real products.
- **First-person edition** ([14](https://github.com/OminousIndustries/gridlock-02/pull/14), freapsy, 23 December, open, 96,776 lines added). A separate copy of the game for Apple Silicon with 26 MB of data. It contains 4, 5, 7, 11 and 13, so their terms apply. The figures and textures are said to be CC0, from MakeHuman and Poly Haven. The Metal renderer is worth reading if Apple ever drops OpenGL.
- **HDR and adaptive resolution** (4 and 5, about 900 lines for the first commit alone). Bound to the author's own windows for Windows and Linux; ours go through SDL. The author has not tried it on a real HDR screen or on native Windows.
- **Jets that can be flown** ([issue 19](https://github.com/OminousIndustries/gridlock-02/issues/19), zjs81, 26 December, open). We have the same standing jets in `src/05_world/39_hudson_vessels.inc`. Flying would need its own handling, and the city is loaded for street speeds.

## What we have already

Not analysed in detail. Say so if you want more about one of them.

| Pull request | What it is | Ours |
| --- | --- | --- |
| [20](https://github.com/OminousIndustries/gridlock-02/pull/20), **new**, sometimesanotion, 26 December, open, 97,612 lines added, 74,543 removed | Source split into 47 files, with CMake and SDL 2 for Linux | `src/`, with rules and tests; SDL 3 |
| [16](https://github.com/OminousIndustries/gridlock-02/pull/16), debamitro, open | Source split into parts | `src/` |
| [1](https://github.com/OminousIndustries/gridlock-02/pull/1), migueljorgeandrade, open | Linux | `src/platform/sdl.inc` |
| [3](https://github.com/OminousIndustries/gridlock-02/pull/3), Exvin2, open | Windows | Windows through SDL 3; F11 taken from there |
| [17](https://github.com/OminousIndustries/gridlock-02/pull/17), Rishabh-Bajpai, open | Windows | Windows through SDL 3 |
| [18](https://github.com/OminousIndustries/gridlock-02/pull/18), xDragoxboi, **closed** without merging | Windows programs, already built | Our own build. Do not run programs from there |
| [8](https://github.com/OminousIndustries/gridlock-02/pull/8), theoparis, open | SDL 3 | `src/platform/sdl.inc` |
| [12](https://github.com/OminousIndustries/gridlock-02/pull/12), nomanshabbir-NoOneDev, open | Linux and Android, touch controls | Android version, `src/23b_touch.inc` |

About pull request 20:

- It removes the Mac version, and its README names source files that do not exist in it.
- Its README also describes a metro, an airport and car parks. **None of that is in its code.** The text seems to come from the fork of Baptiste-Sys32.
- Apart from the split, the differences I found are for Linux. No correction for the game was among them.

The other issues (2, 6, 9, 10, 15) ask for Windows, a split source and a licence. All are settled here. None reports a fault that we share.

## What could not be determined

- **Whether the faults show in play.** The slide of the paint, the missed police calls, the explosion after loading and the backpack were found by reading, not by playing.
- **Whether the claims of the authors are true:** checks passed, speed gained, and how it looks. Films and pictures were not watched.
- **What the last review read in detail.** Only its results are written down.
- **Every line of the big ones.** For 4, 5, 7 and 14 I read the descriptions, the list of commits and the commits named here, not all 127,000 added lines. Smaller corrections may be left in 4 and 5, mostly for their own additions.
- **Pull request 20:** compared by a script that ignores order and layout. It would not notice statements that had only changed places.
- **Which jets issue 19 means.** The picture was not opened.

Other forks were not reviewed, since they are not part of upstream. Two are active and large: [paris-02](https://github.com/Baptiste-Sys32/paris-02) by Baptiste-Sys32 (Unlicense; Paris and a metro) and [forestcity-519](https://github.com/MarcGodard/forestcity-519) by MarcGodard (MIT; London, Ontario, with play over the network).

## Decisions for the owner

1. Shall the two corrections under "Take now" be made?
2. Are the grabs and switch tricks wanted, with 10 % more points for riding switch?
3. Shall the authors of 4, 5, 11 and 13 be asked whether their work may be used under the Unlicense?
4. Are cars of real brands wanted at all?
