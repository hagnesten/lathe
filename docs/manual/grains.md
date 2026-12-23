# Grains

A `grains_2d` is a field of small square cells, each empty or holding one grain: sand that piles up, water that finds its level, oil that burns, lava that turns water to stone and steam. What the kinds are and how they meet is a text file of the game's.

![A cave of grains: sand falling onto a pile, water lying in a basin, wooden posts burning with smoke rising from them, and lava cooling to stone where it meets water](../media/grains.png)

Entity, 2D object, Grains (`entity_create_2d kind=grains`) makes an empty field with its lower left corner at the entity's place. It is drawn with the scene's shapes, sprites and tile maps, sorted by depth like them, one pixel of color a cell, and turns and scales with its entity.

| Field | Default | Meaning |
| --- | --- | --- |
| `kinds` | empty | The `.grains` file with the kinds. Empty uses the engine's own ten |
| `start` | empty | What the field holds when play starts, painted in the editor |
| `cells` | empty | The field as it runs, made from `start` on the first tick |
| `width`, `height` | 256, 144 | The field in cells, up to 8192 a side |
| `pixels` | 16 | Cells in a unit |
| `rate` | 60 | Steps a second, whatever the project's tick rate is; a tick runs as many as have come due, 16 at most |

The system `lathe_grains` steps the fields after the tick's own systems, with the gravity of the 2D physics settings. The cells are part of the world, so snapshots, rewind and replays cover them, and the same start and the same pours give the same cells on every system, with any number of worker threads. Grains that have come to rest cost nothing until something near them moves: a field is stepped in blocks of 64 by 64 cells, and only the part of a block that is awake is looked at. Past 16,384 awake cells the blocks are shared among worker threads.

The field ends at its edges; nothing falls out of it. Grains do not touch sprites, tile maps or physics bodies.

## Painting

With a `grains_2d` selected the bar at the scene view's top left has a brush (Shift+B). Holding it shows a list of the field's kinds and one of sizes, in cells, and a ring in the view as wide as the brush. A drag lays the kind along its way as one step; `air` erases. The move tool (W) puts the brush down.

![Painting water into a field: the brush held in the bar with its kind and size beside it, and the ring at the pointer](../media/grains-brush.png)

| Action | Does |
| --- | --- |
| `grains_brush` | Takes up the brush or puts it down |
| `grains_pick [kind=water] [size=8]` | Picks the brush's kind and size, and takes it up |
| `grains_paint id=@... x= y= kind=sand [size=8] [over=true]` | Lays one round dab, `size` cells across, around a point of the scene. `over=false` fills only empty cells |
| `grains_picture id=@... path=art/cave.png` | Starts the field as a picture, one cell a pixel: each pixel becomes the kind with the nearest color, and pixels less than half opaque become air. The field takes the picture's size |
| `grains_kinds id=@... path=cave.grains` | Writes the engine's kinds to a new file and has the field use it |

## Kinds

A `.grains` file starts with `lathe grains 1`. Each kind is a line with its name and form, followed by lines with its settings, and `meet` lines say what happens when two kinds touch:

```
lathe grains 1

kind "wood" solid
colors "#7a4a2c #6d4126"
weight 600

kind "fire" gas
colors "#ffc65c #ff8a3c"
weight 0.3
flow 1.5
life 0.2 0.6

meet "fire" "wood" makes "fire" "fire" time 0.3
```

| Line | Default | Meaning |
| --- | --- | --- |
| `kind "name" form` | | `solid` stays where it is, `powder` falls and slides down slopes, `liquid` also spreads sideways, `gas` drifts |
| `colors "#rrggbb ..."` | | One to eight colors; each grain takes one of them and keeps it |
| `weight` | 1000 | Kilograms a cubic meter. A heavier powder or liquid sinks through a lighter liquid or gas. A gas lighter than air, 1.2, rises |
| `flow` | 4 | How far a liquid or gas moves sideways, in units a second |
| `slip` | 1 | The chance, from 0 to 1, that a grain on a slope slides in a step. Lower is slower |
| `life least most` | none | How many seconds a grain lasts, picked for each between the two |
| `becomes "name"` | `air` | What it turns into when its life ends |
| `meet "a" "b" makes "c" "d" time s` | | An `a` beside a `b` turns into `c` and the `b` into `d`, after `s` seconds on average; 0 is at once |

Air is always there and needs no line. A file holds up to 254 kinds. When the file is saved while the editor is open or a game runs in it, the change shows at once. A field stores its grains by the place of their kind in the file, so add new kinds after the last one.

## In game code

A `pour_2d` event lays grains into a field, or digs them out with `air`:

```
[[lathe::system ( tick )]]
void water_tap ( lathe::query < const tap& > taps, lathe::emit < lathe::pour_2d > pours ) {

	for ( auto [ one ] : taps )
		pours ( { one.field, one.mouth, 0.25f, lathe::event_key ( "water" ) } );

}
```

`into` is the entity with the `grains_2d`, `at` a point in the scene, `radius` in units, `kind` the `event_key` of the kind's name, and `over` whether grains already there are replaced; without it only air is filled. A pour sent by a `tick` system is laid in the same tick.