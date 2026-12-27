# Level data: what belongs where, how it is stored, and whether to bake it

Three questions, answered with an example level that has one of everything. The short answers:

1. **Map data.** Street names, tram lines, parts of town, shops and places are in the map file already. What is missing is a way to change them in the editor, and traffic of a map's own. Start with an inspector for streets.
2. **Format.** Keep our two formats. No existing format covers what we store, and the ones that come close would only replace the simplest part of our code. Take single ideas from them.
3. **Baking.** Levels need none. Maps do not need it yet. What slowed the start was painting pictures, which is the same for every level: those are now kept on disk.

## The example

```sh
./gridlock --level examples/one-of-everything.txt
```

`--edit` instead of `--level` starts in build mode. What you build is written into `examples/`, so copy both files to another folder first if you want to keep the example as it is.

It is a copy of Melbourne with a showcase in the park between St Kilda Road and Alexandra Avenue. You begin at the arch.

| Where | What it shows |
| --- | --- |
| Along St Kilda Road | Three boxes dressed as a tenement house, a hotel and a theatre; the first one is locked |
| At the arch | An object with two copies, a ramp through the garden wall, paving on a footway of the city |
| Behind it | A shop chosen by hand with windows, a gable, a turned texture, and decals with text and pictures |
| Middle of the lawn | Every ready-made shape, people, birds, sounds |
| Hill and colonnade | Raised, ramped, smoothed and painted land; blocks added, painted, copied in a row and cut |
| Falls | Two ponds at heights of their own, a ford, puddles and a laid deck |
| Expo Drive | A drawn road that passes over Alexandra Avenue and joins it further on |
| Expo Lane | A drawn street with houses filled in, and one house put down by hand |
| Skate Square | Every skate piece and a stunt jump |
| THE GRAND TOUR | A job with every kind of stage, and its phone call |

The six kinds of edit that only New York and Melbourne themselves can have are not in it: hidden pickups and tapes, changed jobs, changed houses, and effects switched off.

`tests/exemplar_test.inc` makes both files with the editor's own steps. `harness exemplar write ../examples` writes them again, byte for byte the same on the same computer. `harness exemplar` is part of `tests/run.sh`: it opens them, looks whether every kind of thing is in there, and plays ten seconds.

## 1. What belongs to the map

| Data | In the map file | Can be changed in the editor |
| --- | --- | --- |
| Street names | `road`, at the end of its line | No. Drawn streets get a name from a list |
| Tram tracks | `road`, a flag | No. Drawn streets never have them |
| Tram lines | `tram`, as a list of street names | No |
| Parts of town | `zone` (areas), `district` (names) | No |
| Traffic | Only indirectly, from the part of town and the width of the street | No. A level can have busy and quiet areas |
| Mix of cars | `cabs` for taxis; the rest is in the program | No |
| Shops | `trades`, by part of town | No |
| Names on the map, hospital, police, home | `mark`, `hospital`, `police`, `home` | No |

What making the example showed:

- **Streets in a park have no traffic.** The part of town decides it, and for a park the figure is 0. The new road stayed empty until the example put another zone under it. In the editor nobody can do that, and nothing says so.
- **Tram lines go by street name.** Renaming a street breaks its line, and two streets with one name are ambiguous. Lines should refer to the numbers of streets.
- **Melbourne is still partly in the program.** About fifty places in the code ask whether this is Melbourne, most of them for its jobs and races. Those belong to the city and not to its map, so a copy does without them.

**Recommendation, in this order:**

1. **Inspector for streets** (tool 6): name, and traffic from 0 to 400 %. New optional words on the `road` line. Traffic of the level's areas is multiplied with it, so existing maps play as before.
2. **Zones to paint**, like land, with the name of the part of town and its trades.
3. **Tram tracks as a kind of street**, then lines that are picked by clicking streets, stored by number.
4. **Places**: home, hospital, police, names on the map.

Traffic belongs to the map if it describes the town (a main road is busier than a lane) and to the level if it describes a situation (a street festival). Both stay useful.

The first and third step change the file and what guests receive, so `NET_VERSION` goes up, and older versions of the game refuse such a map.

## 2. How it is stored

Two files, on purpose:

| | Map | Level |
| --- | --- | --- |
| Form | Text for things, then packed cells | Text, a line for each thing |
| The example | 629 KB: 93 KB text, 475 KB cells, 61 KB land under the roads | 9 KB, 80 things |
| Unknown content | Refused | Kept, and written back |
| Can be compared in git | Only by its text part, and only with a tool | Yes, line by line |

Do we create something that already exists? In parts:

| Format | What fits | Why not instead of ours |
| --- | --- | --- |
| [Quake and Source `.map`](https://developer.valvesoftware.com/wiki/MAP_(file_format)) | Closest to our level: text, things with keys and values, solids | Solids are cut out of planes. No outlines with a profile, no streets, no land out of cells |
| [OpenUSD](https://openusd.org/dev/usdfaq.html) | Layers: a level that changes a map without touching it. A text and a binary form of the same content | A very large library, for a game that is one file without dependencies. Our things would all be extensions |
| glTF | Finished meshes for other programs | Describes how something looks, not how it is built. Good for export, not for editing |
| [OpenDRIVE](https://publications.pages.asam.net/standards/ASAM_OpenDRIVE/ASAM_OpenDRIVE_Specification/1.8.0/specification/00_preface/00_introduction.html) | Streets with heights, lanes, junctions, tracks | Only streets. Worth a look as an import |
| OpenStreetMap | Names, tram routes, houses of real towns | A source, not a format for a game. Its licence asks for credit |
| Minecraft worlds | Our cells came from one | Blocks only |
| JSON | Every tool reads it | Replaces only the splitting of a line into words. The limits, about which most of our code is, stay the same |

The USD, OpenDRIVE and Quake rows were checked against the linked pages. The rows without a link are from general knowledge.

**Recommendation:** keep both formats, and take three ideas over:

- **Unknown lines in maps are kept** as in levels, or a line `needs <word>` says what a program has to know. At present each new word makes a map unreadable for every older version.
- **`gridlock --unpack` and `--pack`:** a map as a folder with its text and its cells apart. Then git can compare names, streets and houses.
- **One file for passing on:** level and map together. Two files that belong together get separated. Since this change the map is also found beside its level, which helps with folders but not with single files.

## 3. Baking

Measured with `TIME=1 harness exemplar` on one Mac with Apple silicon, optimised build, without a window:

| Start of the game with the example, before the pictures were kept | Time |
| --- | --- |
| Paint signs, shops, props | 1,260 ms |
| Paint pictures for decals | 1,710 ms |
| Far view of all 449 tiles, on several threads | 210 ms |
| Open and unpack map and level | 50 ms |
| Lay streets and footways | about 1 ms |
| Everything else | about 1,200 ms |
| **Together** | **about 4,400 ms** |

| Tiles, each built alone on one thread | Tiles | Together | Slowest | Triangles |
| --- | --- | --- | --- | --- |
| What the level adds | 6 | 0.7 ms | 0.5 ms | 21,000 |
| The map, in the park | 12 | 281 ms | 32 ms | 493,000 |
| The whole map | 449 | 14,100 ms | 310 ms | 15,600,000 |

- **The level costs nothing worth saving.** Baking it would take away editing while playing, and would gain less than a millisecond.
- **The game bakes maps already,** tile by tile on worker threads, shortly before somebody gets there. Half of the tiles take less than 19 ms, nine of ten less than 61 ms. The slowest are buildings out of blocks that came with Melbourne.
- **A baked map would be about 1.1 GB** before compression, instead of 0.6 MB, and would have to be made anew after each change of the program.
- **The pictures were two thirds of the start,** and they are the same for every map and level. The decals accounted for 1.7 seconds of it. That came with the decal tool.

**Recommendation:** no step of compiling for whoever makes a level. Instead, in this order:

1. **Keep the painted pictures on disk** after the first start. **Done:** the example now starts in 1.6 seconds instead of 4.4. The first start of each new version, and of each look of a city, still paints, and takes 0.2 seconds longer than before. Maps of your own share the pictures of the city that they look like. See `src/05_world/47a_picture_cache.inc`.
2. **A check before passing on,** in the editor: what is in vain, which job cannot be finished, which tiles are slow, how near the limits are. Most of it exists and only has to be shown in one place.
3. **Only if large maps stutter:** keep finished tiles on disk for the slowest ones, made while playing and never part of the level.

What these figures do not say: how it runs on a slower computer, how long the graphics card needs for each picture, or how a level near its limits of 4,000 things behaves. Earlier measurements of full tiles are in [SHAPE_BUILDINGS_PLAN.md](SHAPE_BUILDINGS_PLAN.md).

## Repaired on the way

Nobody could draw a street into St Kilda Road or Alexandra Avenue. The two cross without a junction, one over the other, and dividing one of them made the editor check that old crossing as if it were new. Streets that came with a map are now only checked against what has been drawn.
