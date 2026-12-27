# Plan: buildings out of shapes, and roads at a chosen height

Shapes can already be combined into objects. What they lack to pass for a building of the city: textures that fit, and shop fronts, windows and doors. A bridge out of shapes lacks a road that traffic uses. And a finished shape needs a lock.

**Built so far:** the lock (step 1), scene `harness lock`; the texture (step 2), scene `harness texture`; shop fronts and doors (step 3), scene `harness fronts`; windows, roofs and whole buildings (step 4), scene `harness walls`; roads over one another and at a chosen height (steps 5 and 6), scene `harness over`. That is all of this page.

Asked for on 2026-12-27. Where this page says *suggested*, whoever builds it may choose otherwise and says so here.

## What is missing

| | Today | Step |
| --- | --- | --- |
| Lock | A shape is safe only while somebody else has it in hand | 1 |
| Size and place of a texture | Fixed: metres along the shape, from its middle | 2 |
| Shop fronts, windows, doors | Only on the buildings of the city and of maps | 3, 4 |
| Roads over one another | Two roads that cross always get a junction | 5 |
| Height of a road | Follows the land; a bridge only over water or more than 3 m of air | 6 |

Steps 1 to 4 touch the same files and are built one after another. Steps 5 and 6 are about the map, not the level, and are built beside them.

This was read out of the code. Nothing of it has been tried yet.

## Rules for all steps

- The host decides. Everything that arrives is untrusted: limits belong into `Level::check` for the level and into `pass` and the step itself for the map.
- A level or a map without any of this is written as before, letter by letter. What an older version cannot read is said in the guide.
- Undo, redo, copies, several players and saving have to work for each step before the next one begins.
- `NET_VERSION` went from 17 to 19 when everything was joined.
- No more than 400 letters in a line of a level (`Level::LINE`). A shape with 16 corners and 6 rises needs most of them already, so measure the longest line before anything is added to it.

## Step 1: the lock

- For a shape that stands alone and for a copy of an object (`ED_SHAPE` without `of`, `ED_STAND`). It is saved with the level.
- While it is on, nobody can move, turn, reshape, repaint, merge, take apart or remove it, not even whoever set it. All of that is refused by the host, in `Building` and `Workshop`, not just by the keys.
- Copies share their parts: while one copy is locked, the parts cannot be changed through another one.
- Whoever may build may unlock. Taking a new copy of something locked is allowed; the copy is not locked.
- Undo must not change what is locked now. Setting and taking off the lock can itself be undone.
- Works on a selection. The inspector shows it, and the thing itself has a mark while it is under the cross.
- Decals on a locked shape stay free: they are things of their own.

**Built.** The key is `;`. What was decided while building:

- The lock goes on and off alone. A change that also moves or paints the thing is refused, so nobody changes something locked by taking the lock off in the same breath.
- An undo or redo that would change something locked is refused, and that step is forgotten, as with things that somebody else has changed since. Kept, it would stand in the way of everything done before it.
- Shaping the land still lifts and lowers what stands on it, also what is locked. Otherwise it would hang in the air.
- Whoever has a thing in hand keeps it: nobody else can lock it meanwhile.

## Step 2: size, place and direction of a texture

- Size (suggested 0.1 to 10 times), shift along and up, and a turn. For the whole shape, or for one side.
- Sides are numbered as the outline is; the top and the underside count as sides. When corners are added or taken away, the values follow the side that they belonged to.
- `Kit::shape` in `05_world/46f_level_pieces.inc` works out where the pattern lies. Near and far version have to agree, and where a curve goes on there must be no seam that was not there before.
- Find out which finishes take their pattern from these coordinates and which from the place in the world, or from a grid of the shader. Those that cannot be moved this way need a way of their own, or the inspector says that it does nothing there.
- Seen at once while the keys are held. A key puts it back to normal.

**Built.** With a shape open: `[` `]` size, `,` `.` turn (15°, with Shift 1°), arrows move it 2 cm (with Shift 20 cm), SPACE puts it back. Z and C reach the underside and "All sides" too. What came out:

- Nearly all finishes take their pattern from the coordinates of the wall, so one way is enough. Paint has no pattern. Glass has none on tops and undersides: its grid is drawn there by the place in the world. The inspector says so in both cases.
- A side with values of its own does not follow "All sides" any more until SPACE puts it back.
- It is kept in lines of its own (`skin of 1000 all size 0.500 turn 45`), because the line of a shape with 16 corners is full. The host sorts them and leaves out what says nothing.
- A new wall, which comes up when a side is pulled out, begins with the texture of all sides. A side that is cut keeps its values on every piece, a round shape that gets corners on all of them.

## Step 3: shop fronts and doors on a side

- **Fronts are the ones of the city:** `Kit::module` and what it calls in `05_world/13_ground_floors.inc` and `13a_shop_fronts.inc`. They are drawn for a wall from `x0` to `x0 + w`, looking along +z, and take their colours from a `Lot`. So a shape needs a small `Lot` made up for it. Nothing of the city may look different afterwards.
- **What can be chosen:** the kind (shop, door, lobby, garage, and so on, whatever works without a building behind it), for shops the trade, the shape of the front and which sign; where it begins, how wide it is, and how high the ground floor is. Several beside each other.
- **How it is kept** (suggested): a line of its own for each front, with the number of the shape and of the side, as parts name their object. A front goes, moves, is copied and is locked with its shape, also inside an object.
- **Where:** sides that are flat and upright. A curved or sloping one is refused with the reason. A front that no longer fits after the shape was changed is not lost silently: the host refuses the change or shortens it, and the editor says which.
- **The wall behind it:** recessed doors go into the wall. Find out how deep, cut the side open there or refuse shapes that are too thin.
- **Solid things** (steps, counters, crates) have to be in `solids`, or be left out.
- **Limits** for a tile and for the level, from measurements: triangles and time to build a tile, against a block of the city.
- **Far away** a front becomes a flat picture or a colour, as houses do.

**Built.** The fronts are in the catalogue below the paints. What came out:

- **Kinds:** shop, house door, door with steps, lobby, door with a canopy, hotel, loading dock, theatre, garage, bank, gate, firehouse, barred windows. The shops of the old street, which were modelled one by one, are not among them.
- **The wall is cut open** where a front is, as wide and as high as its ground floor. How thick the shape has to be behind it: 0.85 m for a shop, 5.7 m for a lobby, a hotel and a door with a canopy, which have a room behind the glass, and 0.1 to 0.6 m for the others. Two lobbies on neighbouring sides may still show through each other near the corner: only the outline is looked at, not the other front.
- **A gate** always has its shutter down. The open one shows a yard of 5 m.
- **Tall signs** over the pavement (hotel, theatre, garage) are left out where the shape is too low for them.
- **Solid things** before a front are solid, as in the city, and are counted into the 2000 of a tile. One cannot walk into a recess: the shape stays solid behind its wall.
- **When the shape changes** a front stays where it is in the city, also when its side is cut into several. If it does not fit any more, the change is refused, and the editor says which front it is. Nothing is shortened by itself.
- **From afar** a front is a flat picture, as at houses.
- **Limits:** 24 fronts on a shape and 96 in a tile of 64 m. Measured (Apple silicon, `TIME=1 harness fronts 1`): 96 shops of 6 m are about 23,000 triangles and take 1.0 ms; the largest single front has 1,300. A block of New York has 20,000 to 66,000 triangles and takes 0.8 to 2.6 ms. So a full tile costs about as much as one more block.

## Step 4: what is above the shop

- Rows of windows: style, height of a floor, first floor, colour of the wall. The shader behind `Kit::windows` draws them on one flat piece; upper fronts with depth come from `13b_upper_fronts.inc`.
- The edge of the roof (`roofEdge`), on sides that end at the top of the shape.
- **Dress it like a building** in one go (suggested): ground floor, windows and roof edge for all flat sides, from one of the kinds of building in `HOUSE_USE`. Everything can be changed afterwards.
- Lights at night as in the city.

Done when a box dressed this way, beside a building of the city of the same kind, passes for one in pictures by day, by night and from afar.

**Built.** Windows, roofs and buildings are in the catalogue below the fronts. What came out:

- **Eleven kinds of windows** as the houses of the city have them, one line for a side. Where they begin and how high a floor is can be chosen; the number of rows and of windows in a row follows from the size, so that only whole ones are drawn.
- **Fire escapes** come with tenements of three floors and more, wider than 5 m, whose windows begin above 3.2 m. Most looks have one, as in the city, and nobody can climb them.
- **The edge of a roof** is drawn where the side ends at the top of the shape. It has no solids: one walks over it. On the roof itself nothing is added; water tanks, sheds and billboards of the city are not among it.
- **Dress it like a building** takes colours, heights and style from `CityPlan::dress`, the same dice as for a new house. The side that is pointed at gets the ground floor of its kind, with shops beside it where the city has them; every other flat side gets plain walls with barred windows. A shape that is too low for the ground floor is refused with the reason; one that is too thin for a hall gets a house door. Steps, plazas, building sites, parking lots and gardens are not among the kinds.
- **Limits:** one line for a side. In a tile each counts as one front, so the 96 are enough for about eight dressed buildings. Measured (`TIME=1 harness walls 1`): a dressed building of ordinary size has 600 to 8,200 triangles, at most 250 from afar, and adds 0.04 to 0.35 ms to a tile. The building of the city in its place adds 450 to 6,000. The block around it has 23,000 to 90,000 and takes 1.0 to 3.7 ms.
- **Looked at** in New York, in the place of a house of the same kind and with the same neighbours: by day and by night all fourteen kinds; from afar tenement, brownstone, loft, both apartment houses, hotel, glass tower, shops and workshop. The others were hidden behind their neighbours there. What gives a shape away from above is its bare roof. The offices, new apartments and glass tower of the city are higher than the 40 m that a shape can have; several shapes on top of each other do that.
- **Windows and fronts keep apart:** windows that would begin lower than a front of the same side is high are refused, and so is the other way round.

## Step 5: one road over another, a trial

The part that nobody has tried. Before step 6 is built:

- `Shaping::put` in `city/05d_shaping.inc` makes a junction wherever two lines cross. If the heights there differ by enough for a bus and the deck (5 m suggested), there must be none.
- The land has one ground and one deck above it. So one road on the ground and one over it is possible; two decks over each other are not, and are refused with the reason.
- `derive`, `box`, footways, kerbs, street lamps, trees and paint work cell by cell from the nearest road. They have to keep the two apart.
- `RoadMap::lay`, looking for the nearest lane, traffic, buses, parked cars, police, the walkers' `WalkNet`, the chart and routes: each has to go by height as well where it looks around itself in the plane only. The bridges and underpasses of Melbourne show what works already.
- **Trial:** a scene with a road over another, straight and at an angle, in which cars and walkers use both for ten minutes. Nobody changes from one to the other, falls through or stops for what is on the other.

If that needs large parts of traffic or of the land to be rebuilt, the work stops here, with a report of what stands in the way.

**Built, and the trial went well.** Traffic, police, routes and walkers needed next to nothing, as they go by height already. The scene is `harness over 1 10`, ten minutes at each of two crossings:

| | Straight, 6 m up | At 40 degrees, 5.2 m up |
| --- | --- | --- |
| Cars that drove through, below and above | 45 and 40 | 41 and 65 |
| Walkers, below and above | 78 and 179 | 86 and 91 |
| Changed level, fell, or waited for the other road | 0 | 0 |
| Room below; a bus is 3.10 m high | 5.10 m | 4.29 m |

- **Room:** two roads pass from 5 m of difference on, measured from road to road; the deck is 0.9 m of that. Over tracks it is 8.5 m, for the poles of the wires. Less than 3 m makes a junction, and in between the road is refused.
- **Angle:** any. 12 degrees was tried. Two roads that meet in a junction still need a wider one.
- **The land:** `Shaping::look` tells for each cell which road has the ground and which the deck. The lower one always stays on the ground, also when somebody digs there later. Where three would lie over each other, or the lower one would have to be a bridge itself, the road is refused.
- **What had to change elsewhere:** walkers, and officers on their beat, now see the edge of such a bridge, because in the first trials some went over it; no lamp reaches up into the road above; nobody parks on or under a bridge, as in Melbourne; the chart draws the bridge last, with a rim. The underside of the deck is closed at the kerb.
- **Only near such a road** is any of this used. Maps without one come out bit by bit as before: `harness sums` prints digests for that.
- There is no railing. Cars that are knocked aside, and the player, can go over the edge.

## Step 6: roads at a chosen height

- While a road is drawn, each point has a height: that of the land as before, or one that is set with the keys for a locked height that the other tools have.
- Between the points the road runs evenly, at most 10% steep. Too steep is refused, with the piece shown.
- More than 3 m of air makes a bridge by itself, as today; less, a bank. Also over dry land and over roads.
- A road that begins at an existing junction or road takes its height.
- Shapes are not touched by it. The guide says how much room traffic needs, so that a bridge of shapes can be built around the road: nothing between 0.13 and 3.6 m above a lane.
- One step of the map (`MapStep`), with its heights in it, that comes out the same on every computer. Old steps stay as they are.

**Built.** With a road in the hand (**6**):

| Key | What it does |
| --- | --- |
| SPACE | Locks the height of what the cross points to, and lets go of it. Points that are set meanwhile lie at that height, others on the ground |
| G, H | The locked height lower, higher by 0.1 m; with SHIFT by 1 m |
| CLICK, RMB, F | Set a point, take one back, build it, as before |

- The cross then moves in the plane of the locked height. The panel shows how high that is above the ground, and how steep the road gets; a piece that is too steep is red.
- **Between two points** of which one was set the road runs evenly, at most 10% steep, and level for up to 14 m beside a junction or an end. Between two others it follows the ground.
- **At its ends** it takes the height of the road or junction there. Where two lie over each other, that of the one nearer to the height of the point.
- **30 points** at most, half of what an ordinary road can have, because the heights travel in the same list. Heights from -20 to 200 m.
- 3 m or less above the ground is a bank, below the ground a cutting, more a bridge.
- A road without any height joins and crosses others as ever, but passes below or above one of these where there is room.
- The step is `HIGH_ROAD`. In the file such a road is called `high-road`; versions from before refuse a map that has one. All others are written as before.
- **For a bridge out of shapes:** leave everything between 0.13 and 3.6 m above a lane free, and the footways too.
- A road that has such heights cannot be changed afterwards. Take it away with X, or back with T, and draw it again.

## Checks

- Each step gets a scene of its own in `tests/`, with several players, undo, saving and reading again, damaged and hostile lines.
- `tests/layers.py`, `tests/ownership.py`, `tests/headers.sh`.
- `tests/compare.sh`: the city without any of this must be as before. Pictures of the city do not repeat exactly from one run to the next at the moment, even with the same version, so go by the world and the sound, and say so.
- Full runs of `tests/run.sh`, also with `asan`, once everything is joined.
- Pictures of what one can see. The window, the keyboard and the sound device are tried by a person.
