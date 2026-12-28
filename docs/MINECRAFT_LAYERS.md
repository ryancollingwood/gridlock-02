# Minecraft worlds: tunnels, and places that lie over each other

How the converter in `tools/minecraft/` treats them, what it cannot keep, and how to find out what a world has lost.

## Why it is difficult

A Minecraft world is full in all three directions. The land of a map is not: each cell has **one height of ground, and at most one deck over it**. A deck is a bridge, a street over an underpass, or the grass over [a tunnel](BLOCKS_AND_LAND.md).

There is a second place to put things: **blocks**. A cell can have any number of runs of them, one above the other, and one can stand on them. So a third floor need not be land.

## What the converter does

| In the world | On the map | Rule |
| --- | --- | --- |
| A hill of grass or earth, as high as 60 m | Land, with smooth sides | `Ground`, setting `hills` |
| A lawn on a terrace | Land, up to its wall. The wall stands on the lower side as blocks, and the lawn is a deck over the first cell behind it | `Walls`, setting `drop` |
| A tunnel through it | The floor of the tunnel is the land, the hill above it a deck that keeps its grass. Trees stand on it | `Hills` |
| A street through a hill, or over one with a tunnel | It goes on at the height at which it comes to the hill, so `low` is not needed for that | `Roads.follow` |
| Ways below the street | Land. The street, or the grass, above is a deck | `Underpasses` |
| Several floors below the street | The **lowest** is the land. Those between it and the street stay as blocks, with the air above them. A street goes before a lower floor | `Underpasses`, setting `lowest` |
| Stairs between such floors | Land that is evened out. The game lets nobody up a slope of 45 degrees, and that is how steep stairs are in Minecraft | `Underpasses.stairs`, `Slopes`, setting `below` |
| A `low` road through a tunnel | It looks for its middle on the lower level only, and leaves ground alone that is 2.5 m or more above it. If it did not, it would dig a trench where it is wider than its tunnel | `Roads.offsets`, setting `dig` |
| A footbridge over a street | Blocks. It stays whole if there are 4.3 m below it, and goes on to the lawn at its end | `Standing`, setting `clearance_bridge`; `Walls`, setting `gap` |

Where land and a deck, or land and a floor of blocks, lie side by side, one of them reaches a cell further than it has to. Otherwise there would be a ditch, because the height of land goes over from one cell to the next evenly (`Hills.overlap`, `Underpasses.find_sills`). `Roads.sew` takes care that both have the same height there after the roads have been put in.

To switch it all off for a world, set `hills = 0` under `[ground]`, `lowest = false` under `[underpasses]`, `on = false` under `[hills]` and `below = false` under `[slopes]`.

## What was lost

`Lost` walks through the Minecraft world from the streets and looks which floors are still there. The log of the converter then says, for example:

```
lost  97.9% of 116946 cells one can walk on are still there
    lost: 1848 cells below the street, about x 119, z 278, level 16
    lost: 260 cells under a hill, about x 129, z 92, level 30
```

Places are in blocks, as in `city.toml`; the level is the y of the floor. Smaller places than `size` (20 cells) are left out, and so are rooms at street level and above, which are filled in on purpose. What `Buildings` and `Scraps` take away later is not in the list. The number says whether one can stand there, not whether one can walk there from the next floor.

## Measured

`tests/minecraft.py` makes a small world with six places side by side, and a terrace, and converts it, with these rules and without:

| | Without | With |
| --- | --- | --- |
| A street through a hill | The hill is a heap of blocks in steps | Grass, and one can walk over it |
| A footpath through a hill | The tunnel is filled in | It is there, and the hill is grass |
| A station: hall, and platform below it | The platform is filled in | Both, and one can walk from the street down to the platform and up again |
| A footbridge, 6 m above the street | The middle is missing | Whole |
| A street over a street; a passage below a street | Right | Right, and there is grass over the passage where there was |

In the game somebody walked through and over all of these but the footbridge. That was the test program with the real rules for walking, not a person.

A world as large as Melbourne, made of copies of the small one, took 128 s instead of 98 s. It needs 10 GB of memory either way.

## Melbourne

Mini-Melbourne is converted with these rules. What has changed:

- The lawns behind the National Gallery and the Arts Centre are land at 7.8 m. They were a heap of blocks on land at 1.6 m.
- Over Alexandra Avenue there is grass, and the lawn goes on with steps of 17 cm at most. Alexandra Avenue runs in the middle of its tunnel; it lay up to 10 m beside it, and cut a trench into St Kilda Road.
- The footbridge over Sturt Street to the Arts Centre is there. It was taken away to keep the road clear.
- Stairs to the platforms of Flinders Street Station are slopes.
- 99.8% of 338,701 cells are kept; it was 99.5%. There is little below the street in this world, so little could be gained.

`National Gallery and its garden` in `city.toml` reaches 15 m further west, or the game would put a house of its own at the corner of the lawn.

Its `worldSum` is another one now, so somebody with an older version cannot join a game in Melbourne.

## What it still cannot do

- **Stairs above the ground stay blocks,** as at a footbridge. They are too steep to walk up: one gets up only by jumping. See [SLOPED_BLOCKS.md](SLOPED_BLOCKS.md).
- **Floors out of blocks are for people on foot only.** Cars, passers-by and the police know the land and the deck.
- **Three streets above each other** need a list of any number of floors for each cell. That would change `CellMap`, `World::groundMel`, streets, traffic, drawing, all tools of the editor, the map file and the network.
- **Hills of bare stone** are not found, because buildings are of stone, too. `steep` and `roof` under `[ground]` help there.
- **A little of the lowest floor goes** where stairs come down: 46 cells in the test.
- On the slope of a hill one sees a thin seam along the tunnel, as with the tunnel tool of the editor.
- `world.py` reads only the older Bedrock format. Java worlds and newer Bedrock worlds cannot be converted.
