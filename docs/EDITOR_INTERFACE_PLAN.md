# A calmer screen for the level editor: the plan

Written on 2026-12-26, against `078b979`. **Steps 1 to 5 are built, steps 6 to 8 are not.** What the editor can do is in [LEVEL_EDITOR_PLAN.md](LEVEL_EDITOR_PLAN.md); this plan changes only how that is shown and reached.

**The goal:** the screen shows what matters for what one is doing, and nothing else.

**Decided by the owner,** out of three directions: a rail of tools on the left, an inspector on the right, and sizes that stand at the thing itself.

## What is wrong today

- The help lists 19 keys, or 16 with the map tools, whatever one is doing. "Try a new job from here" is there with a ramp in hand.
- Things are chosen one after another with Z and C. One sees a name and "1/7", never what else there is. On a map of one's own, land, roads and blocks are one list of 19 tools.
- Sizes, warnings and messages lie on top of the thing one is placing.
- JOBS and NEW are two shelves for one subject.

## The new screen

```
+--------------------------------------------------------------+
| TEST SPOT  Not saved yet                      +------------+ |
| +----+                                        | LAUNCH RAMP| |
| |Sel |                                        | In your hand |
| |Skat|               +-------+                | Length 3.6 | |
| |Stre|         1.0 m |  the  | 3.6 m          | Height 1.0 | |
| |Find|               | thing |                | Width  1.8 | |
| |Jobs|               +-------+                | ...        | |
| |Hous|                 1.8 m                  | ! warning  | |
| +----+                                        +------------+ |
|            CLICK Put down   RMB Put away   TAB Catalogue     |
+--------------------------------------------------------------+
```

| Part | Shows | When |
| --- | --- | --- |
| **Level** | Name; saved or not; jobs that are spoilt; edits in vain | Always. The numbers of things and tapes move to "All keys" |
| **Rail** | The tools with their keys | Always |
| **Catalogue** | Everything the tool has, beside the rail | Only while TAB is held |
| **Inspector** | Name, every value that can be changed with its two keys, and the warning | Only with something in hand, a job being worked on, or a road being drawn |
| **Labels** | Length, height, width and direction, at the edges they belong to | Only with a thing in hand. Numbers only: the keys are in the inspector |
| **Strip** | Two to four keys for this moment | Always |
| **All keys** | The whole list, for the tool in use | Only after `?` |

What a cross points to is still named below the cross, in one line, as long as the hand is empty.

### Tools

| Key | In a city | On a map of one's own |
| --- | --- | --- |
| Right mouse button | Select: the hand is empty | The same |
| 1, 2, 3 | Build (it was Skate), Props, Find | The same |
| 4 | Jobs: those of the city, and new ones | Jobs: new ones only |
| 5 | Houses | Land: brushes and paint |
| 6 | Decals | Roads and footpaths |
| 7 | Ambient: effects, animals, people, cars, sounds | Blocks: adding, cutting, painting, houses |
| 8 | Scene | Decals |
| 9 | | Ambient |
| - | | Scene |

A tenth tool has the key **-**, because 0 changes between playing and building. The cells of the rail shrink when there are more of them than fit.

### The scene

**Built.** The last tool changes how the place looks while one builds, and nothing else. The clock, the traffic and the people of the game go on, other players see no difference, and with a switch to PLAY everything is back. It stays on with every other tool until it is changed or the game ends; it is not saved.

| Key | |
| --- | --- |
| J, L or the wheel | A quarter of an hour earlier, later. From then on the clock stands still |
| Z, C | Morning, midday, evening, night |
| SPACE | Stops the clock, or lets it run again |
| U | Traffic, with the trams |
| K | People, with the police |
| N | Birds, ships and smoke |
| G | A clear sky: no rain, no fog, dry streets |
| X | All as in the game |

TAB has the same as a list to click. What is hidden is still there: a car that cannot be seen still stands in the way of a thing that is put down.

### Taking away what stands on a map

**Built.** On a map of one's own, with land, roads or blocks as the tool, whatever the cross points to is outlined in orange if it came with the map: a structure out of blocks, or a building of the model. Its size stands below the cross, and **X** takes it away. T brings it back, as long as nobody has changed roads or buildings since. A structure comes before a road or a block; pointing at the ground still means the road or the block.

A pull with a brush that begins on a structure, or on a street that came with the map, says that it changes nothing there. Footways can be unlocked: see below.

### A height for the land

**Built.** With Raise, Dig, Level or Smooth the inspector shows the height of the ground under the cross; while Level is held, the height that it spreads.

| Key | With Level, Raise or Dig |
| --- | --- |
| SPACE | Locks that height, and lets go of it again |
| G, H | The locked height lower, higher by 0.1 m; held, it goes on; with SHIFT by 1 m |

A locked height stays the same wherever the mouse goes and with all three brushes. Level makes everything that high. Raise and Dig stop there, and leave alone what is beyond it. A ring shows it in the air, and below the cross stands how far the ground is from it.

### Water and puddles

**Built.** Water and Puddle are brushes of the land, on a map of one's own.

| Key | With Water |
| --- | --- |
| Left mouse button | Paints water. It stands as high as the water beside it, or as the land where the stroke begins |
| K, I | How deep it gets, from 0.3 to 10 m |
| SPACE | Locks the height of the surface; G and H change it, as with the land |
| F | The whole pond under the cross gets the locked height |
| X | Takes the whole pond away |

Raise, Dig, Level and Smooth work on the bed of the water: the surface stays where it is. If two waters of different height touch, or water stands above the land beside it, water falls there. The inspector warns of the second.

Puddle paints with the left mouse button, and wipes away with X held. It works on streets that came with the map too, and changes no height.

### Footways

**Built.** The land tools leave the roads, tram tracks and footways of a copied city as they are. **V** unlocks its footways for the brushes, the slope and the paint, and locks them again; the inspector shows which it is. They are locked when the game starts. Roads and tram tracks stay as they are either way, so beside an unlocked footway the kerb becomes a step where the land is raised.

This is also the way to level bits of footway that are left over where a structure was taken away. On a map that was begun in the editor there is no such key: its footways follow their roads.

### What has been clicked stays in place

**Built.** With an empty hand, a click selects a thing. It stays where it is, and the inspector shows it:

| Key | What it does |
| --- | --- |
| Mouse, WASD, E, Q | Only the camera moves |
| Arrow keys | Move it over the ground by 0.1 m, along the axis of the city nearest to where one looks; held, they repeat. They do not move the camera meanwhile |
| SHIFT and an arrow | Larger steps: 1 m |
| V | Half metres: the arrows go from line to line, 0.5 m or, with SHIFT, 2 m |
| The keys for size, direction and height | As before |
| SPACE | Lets it follow the cross, as it always did before |
| Click | Keeps the changes, as one step to undo |
| Right mouse button | Leaves it as it was |
| X | Takes it away |

It keeps its height above the ground, so on a slope it goes up and down. Buildings are not moved, so nothing changes for them. A new thing and a copy follow the cross from the start.

So 4 and 5 become one, and 6 becomes 5, or 5, 6 and 7. All other keys stay, except these:

| Key | Today | New |
| --- | --- | --- |
| TAB | Hides and shows the help | Held: the catalogue is open and the pointer is free |
| `?` | Nothing | Shows and hides all keys |

On a keyboard where `?` lies elsewhere, SDL knows only the key beside the right SHIFT. There "Keys" at the foot of the rail can be clicked while TAB is held.

## How it will work

**What to show is decided in one place.** Today `Editor::paint` asks again and again what is in hand. Instead one function looks at the editor and answers with plain data: the title, the rows, the warning, and the keys of the strip. The panels only draw that. The tests can then read it without looking at a picture.

```cpp
struct PanelRow { std::string name, value; float share; const char *less, *more; };  // share: where between least and most, or -1 for no slider
struct Panel { std::string title, about, worry; std::vector<PanelRow> row; std::vector<KeyRow> strip; };
```

**Rules that this must not break:**

- **No new entry in `enum Key`.** `Input` is sent to the host with `K_COUNT` keys, so that would mean a new `NET_VERSION`. `?` and `7` go from `DeskEvent` straight to the editor, like the letters of `JobSheet::event`.
- **The pointer.** `Window::grab` holds it as long as there is no menu, and a click takes hold of it again. While TAB is held it has to be free, and clicks belong to the panels. It is taken hold of again when TAB is let go, unless the window has lost the keys meanwhile (`away`).
- **Every value still has its keys.** The mouse is a second way, never the only one: the tests press keys, and so does whoever flies.
- **The panels change nothing themselves.** A slider goes through the same limits as the key: `Editor::shape`, `HouseTool::shape`, `MapTool::shape`.
- **All sizes are in units of the 720-high canvas** of `Ink`. The panels have to fit a window of 4:3 too, which is 960 units wide.
- **With others in the city** `Chat::draw` writes at the lower left, from x = 30, where the rail will be. While somebody builds it has to begin to the right of the rail, and to stay above the strip. The colour and name of whoever holds a thing stay where they are.

**Where it goes:** a new `src/22f_editor_panels.inc`, included before `23a_editor.inc`, with `22f_` in the layer `app` of `tests/layers.py`. `23a_editor.inc` keeps the lines and frames in the city.

## Steps

One commit or a few for each. Every step leaves an editor that works.

| Step | What | Size | Needs |
| --- | --- | --- | --- |
| **1** (built) | Move the panels into a file of their own | Small | |
| **2** (built) | The strip, and all keys on `?` | Small | 1 |
| **3** (built) | The inspector, for reading | Medium | 1 |
| **4** (built) | Labels at the thing | Small | 3 |
| **5** (built) | The rail, and the new order of the tools | Medium | 2 |
| **6** (built) | The catalogue, and a free pointer | Large | 5 |
| **7** | The mouse in the inspector | Medium | 3, 6 |
| **8** | Jobs in the inspector | Medium | 3, 5 |

**After step 5 the screen is calm already.** Steps 6 to 8 make it quicker to use. That is a good moment to play it and decide again.

### What was built, and what is different

- **Steps 1 to 3 are one change:** moving the old panels first made no sense, as nothing of them was left.
- **4 pressed once more** goes from the jobs of the city to new ones and back. Without a catalogue that would be up to forty presses of C.
- **Z and C pass over what cannot be had:** a stage without a job, another place without a search. Before, one got stuck there, and also at "The last jump" when there was none.
- **The right button** leads from land, roads and blocks back to an empty hand.
- **Sizes** stand at the nearer edges, and of those at the one that lies furthest out in the picture, so that they do not cover the thing.
- **A direction is written "15 deg":** the letters of the game have no degree sign.
- **The switch BUILD / PLAY** was asked for later. It stands beside the name of the level while one builds. In the street it shows below the money, only if one can build: alone after one has begun to build, with others if the build mode allows it. The key alone still works in a level that one only plays.
- **Build mode** (disabled, host only, everyone) is set on the page for playing with others, before or after the city is opened. Whoever is building when it is switched off is back in the street.
- **The catalogue** always lists the kinds of buildings, but they can be chosen only with one in hand; otherwise it says to click one first. While it is open the number keys and Z and C still choose, and nothing else does anything. Opening it leaves in his hand what he has.
- **What rolls and what can be clicked** is in `19a_rolling.inc` now, for the menus and the catalogue.
- **Not tried by a test:** the free pointer itself, with Cocoa and with SDL. `testCatalogue` clicks where things are drawn.
- **Checked by** `testPanels` in `harness editor`: every value of every piece and pickup changes with the keys that stand beside it; no panel or size lies on another one, once round three pieces.

### 1. A file of their own

Only moving. **Done when** `harness editor`, `houses` and `shapekeys` pass, and their pictures (`LOOK=<folder>`) look the same as before.

### 2. The strip

`Panel::strip` for each state: empty hand, thing in hand, building in hand, brush, line, block, job. The old list becomes "All keys", closed at the start.

**Done when** a test goes through all these states and finds at most four keys in the strip, and none that does nothing there.

### 3. The inspector, for reading

Rows for pieces, props, pickups, jumps, buildings, brushes and roads, each with its value and its two keys. Warnings of `worryText` move into it, and so does the reason why something was refused. Short messages such as "Saved." stay above the strip.

**Done when** a test finds, for every kind of thing, a row for each key that changes it; the value in the row is that of the thing in hand; and with an empty hand there is no inspector.

### 4. Labels at the thing

For pieces: length, height and width at the middle of the edges that are nearest to the eye, and the direction at the arrow. The one that has just been changed lights up for a second. A label is left out where it would lie outside the picture, below a panel or on another label.

Buildings show their floors only. Props have no sizes, so only their direction.

**Done when** the scene turns once round a ramp and no two labels overlap, and none lies below a panel.

### 5. The rail

The chat moves to the right of it in the same step.

`SHELVES` becomes a list of tools that depends on where one is. JOBS and NEW become one tool, with the jobs of the city first and then "A new job", its stages and "Another place". The map tools become three.

New icons in `Ink::paintIcon`: select, street, house, land, road, block. Those for skate, find and jobs exist (`IC_RAMP`, `IC_TAPE`, `IC_JOB`).

This changes what the keys 4 to 7 do. The scenes `editor`, `houses`, `leaps`, `own` and `shapekeys` press them, and have to follow **in the same commit.**

**Done when** every thing that could be reached before can still be reached, which a test counts from the shelves before and after; and the keys in `README.md` are right.

### 6. The catalogue

While TAB is held: everything of the tool beside the rail, the pointer free, and the camera still. A click takes a thing and lets the catalogue close with TAB. Another tool of the rail can be clicked too. What does not fit is rolled with the wheel: `Front::Roll` and `Front::spot` do both already, so take them out of `Front` for both to use.

- The seven pieces to skate get a drawing. Everything else is a list of names at first: real pictures of the almost thirty props would be a step of their own.
- The jobs of New York are a long list, so they stand under the name of each job.
- Z and C keep working without the catalogue.

**Done when** a test holds TAB, clicks each entry of each tool and has it in hand; the picture does not turn meanwhile; losing the window while TAB is held leaves nothing pressed; and **somebody has tried it in a real window, with Cocoa and with SDL,** as no test covers the pointer.

### 7. The mouse in the inspector

While TAB is held, sliders can be dragged and the two buttons beside them pressed. Dragging is one step to undo, not a hundred.

**Done when** a test drags each slider to both ends and gets the limits that the keys have.

### 8. Jobs in the inspector

With a new job: its stages in order, the chosen one lit, and what is on its sheet. F still opens it for typing, now in the inspector instead of over the middle of the picture. SPACE tries the job from that stage. `JobSheet::rows` and `JobSheet::write` stay as they are; only `JobSheet::paint` changes.

**Done when** the parts of `harness editor` about sheets pass, and a job with 24 stages can be rolled through.

## Checks

- After every step: `tests/run.sh` and `tests/run.sh asan`. Until then, `editor`, `houses`, `leaps`, `own` and `shapekeys` answer in seconds.
- Without a level nothing may change: `tests/compare.sh` says `same`.
- **The tests cannot see whether it looks right.** Look at the pictures of `LOOK`, also at 4:3, and play steps 5 and 6 in a real window.
- Bring `README.md` ("The keys are shown at the side") and [ARCHITECTURE.md](ARCHITECTURE.md) up to date with step 5.

## Risks

| Risk | Answer |
| --- | --- |
| The free pointer behaves differently with Cocoa and SDL | Step 6 is last but two, and everything works without it |
| Whoever knows the old keys presses the wrong one | Only 4 to 7 and TAB change, all but TAB in one step, and the rail shows them |
| Panels cover the thing | It stays at the cross, in the middle, and the catalogue is open only with TAB |
| Branches that change `23a_editor.inc` | Do step 1 when no other one is open: `git worktree list` |

## Later

- Pictures of the props in the catalogue.
- Controls for fingers. The editor is left out on Android today ([ANDROID.md](ANDROID.md)); buttons that can be clicked are a first step towards that.
