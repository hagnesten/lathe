# Playing

`src/play` runs a game: the editor's Play, the play tools over MCP and every shipped game use the same code, so a game behaves the same in all three.

## The play world

`play_start ( state, authored, modules )` writes the authored world to its binary form, reads it into a new play world, registers the modules and the engine's own systems, and builds the schedule. Each `play_tick ( state, devices )`:

1. Samples the game's action file from the devices, if there is one, and applies held actions ([workshop.md](editor.md#play-tools)).
2. Writes the result to the `input` resource, runs the input phase, then the tick phases.
3. Records the tick's input, and a snapshot of the world every 30 ticks, so the game can be rewound ([workshop.md](editor.md#rewind)). A shipped game sets `remembering` off and keeps none.

`play_draw` sets the `view` resource to the box it draws into and runs the frame and draw phases, with module drawing and the engine's shapes going to the canvas.

## Shapes and cameras

![The editor's game view drawing a scene of three shapes with no game code](../media/shapes.png)

The engine draws scene entities itself, so a scene made in the editor shows in the game with no game code. Two built-in components, saved in scenes and editable in the inspector, drive it:

| Component | Fields |
| --- | --- |
| `shape_2d` | `kind`: 0 a box, 1 a circle; `color`: red, green, blue and alpha. The default is a white box |
| `camera_2d` | `height`: how many units of the world the view shows top to bottom, 10 by default; `background`: a color filling the whole view before anything else is drawn, clear (nothing) by default; `pixels`: for pixel art, how many art pixels make one unit (0, off, by default). With `pixels` set the view zooms by whole steps only, the step that comes nearest to showing `height` units, and the camera and every shape, sprite and tile that is not turned land on whole screen pixels, so pixel art stays square and never shimmers as the camera moves; `coarse`: with `pixels` set, the view is drawn at the art's own resolution and laid on the screen in whole squares, so sprites that are turned, stretched or bent keep to the art's pixels too, everything stands on one grid, and the view still scrolls by single screen pixels; 2D lights and shadows stay as fine as the screen; `view`: the part of the window it fills ([Split screen](#split-screen)) |
| `sprite_2d` | `picture`: a PNG, JPEG, WebP, GIF, TGA, BMP, HDR, EXR, DDS, KTX2, TIFF, IFF, PCX, PICT, Aseprite or Photoshop file in the game's folder ([importing.md](importing.md)); `color`, multiplying it; `size`, in units times the scale (1 by 1); `pivot`, the point of the picture on the entity's place from 0, 0 at the bottom left to 1, 1 at the top right (the middle by default); `frame`, `columns` and `rows`, to show one cell of a sprite sheet, counted across the rows from the top left; `flip_x` and `flip_y`; `smooth`, off by default so pixel art keeps square texels, on to blend them when scaled; `normals`, an optional normal picture laid out like `picture`, which turns 2D light by the shape it paints ([Lights in 2D](#normals)) |
| `tile_map_2d` | A grid of tiles cut from one sheet: `picture` and its `columns` and `rows`; `cells`, the painted tiles; `color`; `cell`, the size of one tile in units (1 by 1); `width` and `height`, the map in tiles (16 by 16); `smooth`; `solid`, `joined` and `layer`, for collisions; `grid`, the shape of its cells; `art`, the size a tile is drawn at; `rules`, a file that says how its tiles blend, move and collide |

The engine system `lathe_draw_shapes` runs first in the draw phase, so game code draws over it. It places every entity with a `shape_2d` or a `sprite_2d` by its world transform: its position, `rotation_2d` and `scale` combined with its parents', so a child turns and grows with its parent. The size is the scale in units, one by default. Shapes and sprites are drawn together from the deepest `position` z to the nearest, and by stable id where the depth is the same, the shape first when one entity has both. Sprite pictures are read at their full size once and kept; a sheet's cells are cut from it by `frame`. To animate a sprite, add a `flipbook` beside it: `first` and `count` name the run of cells, `rate` how many a second, `loop` whether it starts over (on) or holds its last cell, `playing` whether `time` moves on. The built-in tick system `lathe_animate` adds the tick's step to `time` and sets the sprite's `frame` to `first` plus `time` times `rate`, wrapped by `count`, so animation stays in step with the simulation and replays the same. A sprite with a `skin_2d` is drawn as a mesh bent by bones instead ([animation.md](animation.md#skins)).

### Panels and repeated sprites

A `stretch_2d` beside a `sprite_2d` keeps the edges of its picture their own size while the sprite is stretched, for panels, bars and platforms of any length from one small picture, or repeats the picture instead:

| Field | Default | What it does |
| --- | --- | --- |
| `cut` | 0.25 0.25 0.25 0.25 | the shares of the picture that keep their size at the left, bottom, right and top |
| `art` | 1 1 | the size of the whole picture where nothing is stretched, in units; it sets how large the kept parts and the repeats are |
| `fill` | `stretch` | what fills the length in between: `stretch` one piece, `repeat` it and cut the last one off, or `whole`, as many whole pieces as fit best |
| `hollow` | off | leaves the middle out, for a frame |

The sprite's `size` is the size of the whole panel. With `cut` 0 0 0 0 and `fill` `repeat` the picture simply repeats, from the top left. A sprite too small for its kept parts shrinks them. Each part cuts from the sprite's own cell of a sheet, so a `flipbook` works, and `flip_x` and `flip_y` turn the whole panel over. Unturned parts meet on whole pixels, so no line shows between them. A direction that would take more than 256 repeats, or repeats less than a pixel long, is stretched. A sprite with a `skin_2d` or a `flat_3d` ignores it.

### Cels

A `flipbook` plays one run of cells at one rate. A `cels_2d` beside a `sprite_2d` plays named clips from a `.cels` file, which knows all about a sheet: its cells, the clips in it, how long each step stays, the events steps send, other pictures laid out the same way, and points to hold things at. `cels_create id=@id` writes one for the sheet a sprite shows; an Aseprite file's tags become clips with each frame's own time, and its slices with a pivot become points.

```
lathe cels 1
sheet 8 4
look "plain" "art/hero.png"
look "armor" "art/hero_armor.png" normals "art/hero_armor_n.png"
frame 4 point "hand" 0.75 0.5 30.0
clip "walk" rate 12.0 loop
steps 0 3
step 4 event "foot"
step 5 hold 2.0
clip "hit" rate 15.0 once
steps 8 12
```

| Line | What it says |
| --- | --- |
| `sheet` across down | the picture is split evenly into cells, counted from 0 along each row |
| `size` width height, then `cell` left top width height for each | the cells are of any size and at any place, in pixels of a picture that large |
| `pixels` n | with `size`, how many pixels make one unit; the sprite's `size` then follows its cell |
| `look` name picture, maybe `normals` picture | another picture laid out the same way |
| `frame` n `pivot` x y | the point of that cell on the entity's place; 0 0 is its bottom left, 1 1 its top right. A frame without one leaves the pivot as it is |
| `frame` n `point` name x y, maybe degrees | a named point on that cell |
| `clip` name `rate` n, then `loop`, `once` or `swing` | a clip: over and over, once, or there and back |
| `frame` n `shape` x y for each corner | 3 to 32 corners of what the cell collides as |
| `frame` n `name` name | what the cell is called; no two cells share a name |
| `frame` n `border` left bottom right top | the pixels at the cell's edges that keep their size when the sprite is [stretched](#panels-and-repeated-sprites); needs `size` |
| `step` n, maybe `hold` n and `event` name | the next step shows cell n, stays `hold` times as long as a plain one, and sends the event as it starts |
| `steps` first last | a run of plain steps |

| Field of `cels_2d` | Default | What it does |
| --- | --- | --- |
| `sheet` | none | the `.cels` file |
| `first`, `wears` | empty | the clip and the look it starts with; empty is the first in the file, or for a look the one [a parent wears](#looks-for-a-whole-figure) |
| `shows` | empty | the cell it stays on, by name, in place of a clip |
| `clip`, `look`, `cell` | 0 | what a script chose, over those three |
| `time`, `speed`, `playing` | 0, 1, on | seconds into the clip, how fast they pass, and whether they do |

A script calls `play ( "hit" )` to start a clip over, `keep ( "walk" )` to start it only if another is playing, `wear ( "armor" )` to change the look, and `is ( "hit" )` to ask. With seconds behind the name, `play ( "hit", 0.15f )` or `keep ( "walk", 0.2f )`, one clip fades into the other: the old one plays on below while the new one appears over it, then goes, and what both cover never turns see-through. The clip that leaves sends no events, and a clip started during a fade fades from the newer of the two. Skinned and stretched sprites change at once. Each step's event arrives as a `cels_event_2d` with `who`, the `clip` and `key` (compare with `event_key ( "foot" )`) and the `time` in the clip; when a `once` clip is over one comes with `ended` on. A long tick sends every event it passed, up to 64.

`lathe_animate` moves the clip on with the tick and sets the sprite's `frame`, `columns`, `rows`, and its `picture`, `normals`, `size` and `pivot` where the file says them. A `flat_3d` shows only sheets split evenly.

A sheet need not hold an animation. One of props, icons or panels has cells with names, and `shows` or a script's `show ( "crate" )` puts one of them on the sprite, which stays on it until `play`, `keep` or another `show`. A sprite with a `stretch_2d` takes the border of the cell it shows as its `cut` and keeps its own size, so one sheet can hold every panel of a game. In a picture field, `props.png#frames=props.cels,crate` gives a named cell alone ([importing.md](importing.md#parts-of-a-picture)).

#### Looks for a whole figure

![A knight made of six sprites, twice: in plain steel and in the gilded look, which only the body names](../media/sprite-looks.png)

A look is another picture laid out the same way, and a figure is often several sprites: a body, a head, a shield, a sword. A `cels_2d` that names no look of its own wears what the nearest parent wears, if its own sheet has a look of that name. So one `wear ( "gilded" )` on the body dresses the whole figure, a part whose sheet knows no such look stays as it is, and a part with a look of its own keeps it: a borrowed sword stays the borrowed sword. In the inspector Look says "As its parent" for such a part. Skinned sprites change with the rest, since only the picture is swapped.

#### Colliding as drawn

With a `collider_2d` whose shape is outline and an `outline_2d` ([physics.md](physics.md#outlines)), the outline takes the shape of each frame that has one, flips included, so what is hit follows the picture. `cels_trace` draws the shapes from the picture itself.

A child of the sprite with a `peg_2d` stays on the point it names, frame by frame: a sword in a hand. With `turns` on and a `rotation_2d` it turns as the point does, and with `mirrors` on its own sprite is mirrored when the parent's is flipped; keep the child's `pivot` halfway up for that. On a frame without the point it stays where it was.

Window, Cel Sheet (`view_show view=cels`) opens a view for the selected sprite's sheet, or a button that makes one. The clips are listed on the left. A click on a cell of the sheet adds it after the picked step; the strip below shows the clip's steps, as wide as they stay, with a colored edge where one sends an event, and under it are the picked step's hold and event. The preview on the right plays the clip, or holds the picked step; there the pivot, a cross, and the frame's points are dragged into place, and a new name in Point adds one.

#### Cutting a sheet into cells

![The Cel Sheet view with a sheet of props cut into thirteen named cells, the panel picked, and the borders of the panel drawn over its preview](../media/sprite-cells.png)

Clips and Cells at the top left of the view switch between the clips and the cells. A sheet without clips opens on Cells, and a double click on a `.cels` file in the Content view opens it with a sprite of the scene that uses it, or with a new one when none does.

Cut finds the cells by itself. At gaps takes each thing drawn with clear pixels around it: parts less than Apart pixels from each other count as one, and what is smaller than Least both ways is left out. By a grid takes cells of one size, with a margin before the first and a gap between them, and leaves out the empty ones. A sheet can be cut again after the picture has changed: a new cell keeps the name, pivot, points and border of the old cell it lies on, and clips keep the steps that are still there.

On the sheet a click picks a cell, a drag over nothing draws a new one, a drag inside a cell moves it and one on its edge sizes it, all on whole pixels. The wheel zooms, the middle button moves the sheet, and Delete removes the picked cell. In the preview the pivot and the four border lines are dragged into place. Below it are the cell's name, place, size and border, and buttons that place it in the scene as a sprite of its own, show it on the selected sprite, trace its shape or remove it. Double click a cell in the list to show it.

Every sprite in the scene that uses the sheet follows a change to it at once.

#### In the inspector and by action

In the inspector Clip, Look and Cell are chosen from the file's own. These actions change the file, each as one step that undo takes back:

| Action | What it does |
| --- | --- |
| `cels_create id=@id [path=file.cels]` | writes the file and has the sprite play it |
| `cels_clip id=@id name=walk [frames="0-3 5"] [rate=12] [way=loop] [rename=run]` | makes or changes a clip |
| `cels_step id=@id clip=walk step=4 [hold=2] [event=foot]` | changes one step |
| `cels_look id=@id name=armor picture=file [normals=file]` | makes or changes a look |
| `cels_point id=@id frame=4 name=hand x=0.75 y=0.5 [turn=30]`, `cels_pivot id=@id frame=4 x=0.5 y=0` | places a point or the pivot on a frame |
| `cels_trace id=@id [frames=0-7] [tolerance=1.5]` | gives frames a shape along the edge of what is at least half opaque |
| `cels_cut id=@id [way=gaps] [apart=2] [least=4]`, `cels_cut id=@id way=grid width=32 [height=32] [margin=0] [spacing=0] [empty=false]` | cuts the picture into cells; `pixels=16` sets how many make one unit |
| `cels_cell id=@id [cell=crate] [name=box] [x=4] [y=4] [width=32] [height=32]` | changes a cell, by its name or number, or makes a new one when `cell` is left out |
| `cels_border id=@id cell=panel [left=9] [bottom=9] [right=9] [top=9]` | sets a cell's border |
| `cels_place id=@id cell=crate [x=0] [y=0]` | makes a new sprite that shows the cell, with a `stretch_2d` when it has a border and a collider when it has a shape |
| `cels_remove id=@id part=clip name=walk` | takes out a clip, a look, a cell, or a point from every frame |
| `cels_use id=@id [clip=walk] [look=armor] [cell=crate]` | chooses what it starts with and shows it |
| `cels_show path=file.cels` | opens the file in the Cel Sheet view |
| `cels_list id=@id` | lists the clips, looks, points and cells |

### Pictures along an outline

A `ribbon_2d` beside an `outline_2d` ([physics.md](physics.md#outlines)) draws the outline with pictures, for hills, platforms, walls and pipes of any shape. One picture is laid along the sides and bent round the corners, and another repeats inside a closed outline. Both follow the points as they are dragged, and the outline needs no `collider_2d` to be drawn.

| Field | Default | What it does |
| --- | --- | --- |
| `edge` | none | the picture along the sides, its top on the outside; for an open outline, on the left of the direction it is drawn in |
| `fill` | none | the picture repeated inside a closed outline |
| `color` | white | multiplies both |
| `width`, `length` | 0.5, 1 | how thick the edge is, and how far one repeat of its picture reaches, in units |
| `outside` | 0.5 | how much of the edge lies outside the outline: 0 none, 1 all |
| `tile` | 1 | the size of one repeat of the fill, in units |
| `fits` | off | stretches the repeats of an open edge a little so that it ends with a whole one; those of a closed one always are |
| `smooth` | off | blends between pixels instead of keeping them crisp |

`outline_ribbon id=@id edge=grass.png fill=dirt.png [width=0.5] [length=1] [tile=1]` adds one. With `round` on in the `outline_2d`, the sides bend into a smooth curve through the points, and what collides follows the same curve. A `ribbon_2d` takes its place in the [draw order](#draw-order) by the entity's depth, over a sprite on the same entity. A `glow_2d` does not light from it.

### Draw order

An `order_2d` changes where an entity, and everything under it, draws among the shapes, sprites, tile maps and grains of a scene:

| Field | Default | What it does |
| --- | --- | --- |
| `layer` | 0 | higher layers draw over lower ones, whatever their depth; a child's layer adds to its parents' |
| `axis` | 0 0 | among things as deep, what lies farther this way draws behind: 0 1 puts what stands lower on the screen in front, as in a game seen from above; the nearest parent that sets one gives it to all under it |
| `foot` | 0 0 | the point the axis goes by, from the entity's place: for a tall tree whose place is its middle, the bottom of its trunk |
| `together` | off | draws the entity and all under it as one, with nothing else in between; layers and depths inside order only the group |

So the order is by layer, then by depth, then along the axis, then by stable id. A yard of trees and people needs one `order_2d` with `axis` 0 1 on the entity that holds them all, and `together` on each figure made of several sprites. "Draw one layer nearer" and "Draw one layer farther" in the Entity menu (`entity_front`, `entity_behind`) move the selection a layer. A click in the 2D scene view picks what draws on top by the same order, and a [flood light](#flood-light) sees it too. Ropes draw over all of it.

### Stencils

A `cut_2d` draws its entity, and everything under it, only inside or only outside what another entity draws: a portrait in a round frame, a bar that fills a bottle, a wall with a hole where the player stands behind it. The other entity carries a `stencil_2d`, and may be a shape, a sprite with its frames, a tile map, grains or a `ribbon_2d`, moving and turning as it likes.

![A balloon over hills seen through a round ship's window, and a bottle half full of a red drink: the view and the drink are plain rectangles and pictures, each cut by a stencil](../media/stencils.png)

| Field | Default | What it does |
| --- | --- | --- |
| `cut_2d.by` | none | the entity with the `stencil_2d` |
| `cut_2d.outside` | off | shows what lies outside the stencil instead of inside it |
| `cut_2d.trims` | off | the hidden parts cast no 2D shadow either; off, the whole casts as if it were not cut |
| `stencil_2d.edge` | 0 | 0 cuts as softly as the stencil's own alpha; above 0, what is at least this opaque counts as whole and the rest as nothing |
| `stencil_2d.shown` | off | the stencil is also drawn itself, where its depth puts it |

`entity_cut by=@id [ids="@1 @2"] [outside=true]` cuts the selected entities, and makes the other a stencil if it is none yet. A `cut_2d` on a child takes the place of the one on its parent. A stencil that is gone or turned off cuts nothing, and one stencil can cut any number of entities.

A stencil can carry a `cut_2d` of its own, or stand under an entity that has one, and then cuts only with the part of it that shows: a round portrait in a list that scrolls inside a panel. Of stencils that cut each other in a ring, one counts whole.

A view draws at most 16 stencils, or as many as `stencils` in the [simulation settings](simulation.md) says, up to 256; each is a picture as large as the view. Past those, the rest cut nothing, and the log names each of them once. `trims` follows shapes, sprites as their whole rectangle, closed ribbons, the filled cells of a tile map and the grains that are at least half opaque. A `flat_3d` is not cut, and a hidden part still lights through its `glow_2d`.

The 2D scene view shows the cut as well, and a click passes through what is cut away. The Stencils cut button at its top, or `scene_cuts shown=off`, shows the art whole instead. A stencil that is not `shown` is there as its outline.

A `material_2d` paints any of these with a material's own code; see [materials.md](materials.md#materials-in-2d).

### How it is drawn

The sorted list of shapes and sprites is kept from frame to frame. A frame looks again only at entities stored together with one that was written to, sorts only those whose depth or id changed, and sends the graphics card only the sprites that look different, so a scene that holds still costs almost nothing however many sprites it has, and a moving camera adds nothing. Neighbors in the drawing order that share a picture and `smooth` are drawn in one call.

Pictures up to 256 pixels wide and high are also kept together on shared pages of 1285 by 1285 while the game runs, at most 16 of them, so neighbors with different small pictures are drawn in one call as well. Each picture is copied with its edge pixels repeated around it, so nothing of its neighbors shows, and a picture that changes on disk changes on its page. Nothing has to be set up: make each sprite as its own file. Larger pictures, films and live pictures, and sprites that wear a material, are drawn from a texture of their own; such sprites taking turns at one depth need one call each, so give each picture a depth of its own. `picture_pages` in the [simulation settings](simulation.md) turns the pages off.

Shipping a game puts its small pictures on such pages ahead of time ([ship.md](ship.md#small-pictures)), so the shipped game reads a few pages instead of opening and decoding every file.

Most of a sprite around a tree, a coin or a ray of light is clear, and drawing it costs as much as drawing the art. Each cell of a picture with clear pixels is therefore drawn as a tight shape of up to eight corners around what can be seen in it, with a pixel to spare, and a cell with nothing in it is not drawn at all. The shape is found from the picture when it is first shown, for every cell and flip on its own, and nothing looks different. Sprites that wear a material keep their whole rectangle, since a material may paint its clear parts. `tight_sprites` turns this off.

When a scene has 2D lights and any sprite in it has `normals`, every sprite is sent each frame instead.

The view is centered on the `camera_2d` entity with the smallest stable id, or the one its [`shot`](#several-cameras) puts first, and fits its `height` to the view's height; with no camera, the origin is the middle and ten units fill the height. Game code sees both as `lathe::shape_2d` and `lathe::camera_2d` ([sdk.md](scripting.md)).

The editor's scene view fills each shape in its color and draws each sprite and tile map under the entity's outline, with a thin line around a map's edge ([workshop.md](editor.md#the-scene-view)).

### Following and rooms

![A ball rolling down through the three floors of a mill into a pile of sacks, the view following it and easing from floor to floor](../media/rooms.png)

A `follow_2d` beside a `camera_2d` moves the camera after another entity on every tick, once the tick's own systems and physics have moved it:

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | none | the entity to follow; with none the camera stays |
| `offset` | 0, 0 | from the target to the point the view centers on, in units |
| `box` | 0, 0 | the width and height of the box in the middle of the view the target can move in without moving the view |
| `ahead` | 0 | how many seconds ahead of the target the view looks, along the way the target moves |
| `settle` | 0.3 | after how many seconds the view has covered 95% of the way to a target that moved, the same at every tick rate; at 0 it keeps up exactly |
| `leap` | 0 | a target that moves farther than this in one tick, such as through a door, takes the view with it at once; 0 for never |

#### Rooms

A `room_2d` is a box around its entity, `size` times the entity's scale, that holds the view: while the followed target is inside it, the view shows nothing outside it. Where a room is smaller than the view the view is centered on it. When the target enters another room the view moves over in `ease` seconds (0.5) of the new room, slowly at both ends; where rooms overlap the smallest counts, and outside every room the view is free. A target that turns back halfway turns the view back from where it is. Only the picture is held in: the camera's own `position` keeps following, so the same scene fits a wide and a narrow window. The rest of a `follow_2d`'s fields, `passed` to `held`, are the engine's, kept in the world so rewinding and replays show the same view.

The mill in the clip has no game code.

#### Groups

A `gather_2d` beside the `follow_2d` keeps several entities in view at once, such as all the players on one screen. Every entity with a `gathered_2d` of the same `group` counts. The camera follows the middle of the box around them in place of `target`, and the view grows and shrinks to fit it at any shape of window:

| Field | Default | Meaning |
| --- | --- | --- |
| `group` | 0 | the number of the group to keep in view |
| `edge` | 1 | the room left around the group on every side, in units |
| `least` | 10 | the smallest height of the view, in units, for a group that stands close together |
| `most` | 40 | the largest height of the view; a group spread wider than this no longer fits |
| `settle` | 0.5 | after how many seconds the view has covered 95% of a change in size, the same at every tick rate; at 0 it keeps up exactly |

A `gathered_2d` has the `group` it belongs to and a `size` (1, 1), the box kept in view around its entity, times the entity's scale. Taking the component away or destroying the entity takes it out of the group. While the group is empty the camera follows its `target`, if it has one, and keeps the size it last had. The `follow_2d`'s other fields and the rooms work as they do with one target; a room is found from the middle of the group. While a group is in view the `height` of the `camera_2d` is not used. The fields `span`, `before` and `held` are the engine's.

![Three marbles roll down a hill at different speeds while the view widens to keep all of them in sight](../media/group.png)

#### Backdrops

A `parallax_2d` makes an entity, and everything under it, pass the camera slower or faster than the scene does, so hills far away hardly move while the ground runs by:

| Field | Default | Meaning |
| --- | --- | --- |
| `share` | 0.5, 0.5 | how fast it passes, across and up: 1 as the scene does, 0.5 half as fast, 0 not at all, so it stands still on the screen as a sky does, and above 1 faster, as leaves close to the camera do |
| `from` | 0, 0 | the point, from the entity and in units, at which the camera sees the entity where it was placed |

One inside another multiplies: hills at 0.5 in a group at 0.5 pass at 0.25. Only the picture is shifted (`src/play/sliding`), for each camera on its own: the entity keeps its `position`, and colliders, 2D lights and the shadows sprites cast stay at that place. The scene view shows everything where it was placed.

### Several cameras

With several cameras in a scene, 2D or 3D, a `shot` beside each says which one shows: the one with the highest `rank`, and of equals the one with the smallest stable id. A camera with no `shot` has rank 0. When another camera comes first, because its rank was raised, or the one before it lost its rank or was destroyed, the view blends to it over the new one's `ease` seconds (1); an `ease` of 0 cuts, and so does a change to or from a camera with no `shot`. The place, the turn, the lens, the background and the numbers of a `post_3d` blend, and a 2D `height` by equal steps of zoom; `pixels` and the tone curve are the new camera's at once. Both cameras keep moving during a blend, and a blend that is interrupted starts from what is on screen. A cutscene is a camera of its own with a higher rank for as long as it runs:

```
[[lathe::system ( tick )]]
void vault_opens ( lathe::query < const vault&, lathe::shot > cameras ) {

	for ( auto [ door, camera ] : cameras )
		camera.rank = door.opening ? 10 : -1;

}
```

A `shake` beside a camera lets it be shaken: `amount`, from 0 to 1, falls by `fade` a second (1.5), and the view moves up to `reach` units (0.5, 0.5, 0) each way and turns up to `turn` radians (0, 3D cameras only) times the square of it, `speed` times a second (12). The camera's `position` does not change. Game code sets `amount`, or sends a `jolt` from a tick system: it adds `strength` to every `shake` within `radius` units of `at`, less the farther away, and to all of them at a `radius` of 0.

A `kick` beside a camera moves it the way you draw it: the recoil of a shot, a landing, a step. It has a [curve](editor.md#editing-curves) for each direction, `across`, `up` and `forward`, and for each turn, `tilt`, `swing` and `roll` (3D cameras only), over `lasts` seconds (0.4). A level of 1 is `reach` units (0.3) or `turn` radians (0.05), a level below 0 goes the other way, and a curve that stays at 0 does nothing. The same `jolt` starts it, as strong as it arrives, or game code sets `strength`, from 0 to 1. A kick that comes during another goes on from where the view is. A camera can have both a `shake` and a `kick`.

![A camera's kick in the inspector, its way up drawn as a curve that snaps up and settles](../media/kick.png)

```
[[lathe::system ( tick )]]
void bomb_lands ( lathe::query < const bomb, const lathe::position > bombs, lathe::emit < lathe::jolt > jolts ) {

	for ( auto [ one, place ] : bombs )
		if ( one.landed )
			jolts ( { { static_cast < float > ( place.value.x ), static_cast < float > ( place.value.y ), 0.0f }, 0.8f, 20.0f } );

}
```

### Camera rigs

A `camera_rig` beside a `camera_3d` moves the camera after a `target`, with no code but what turns it. The camera is best left without a parent. `way` says how it moves:

| `way` | The camera |
| --- | --- |
| `orbit` | circles the target at `distance` meters (4), turned by `swing` and `tilt`: a third-person game, or a model on a table |
| `trail` | does the same, but swings round behind the target by itself in about `trailing` seconds (0.8), for a car, a boat or a plane |
| `watch` | stays where it is and turns to the target in about `turning` seconds (0.1), for a camera on a wall |
| `rail` | rides along `rail`, an entity whose children are the points of a line in their order, stays beside the target and turns to it |

It films the point `about` from the target's place (0, 1.5, 0), in world directions, and catches up with it in about `settle` seconds (0.15). `side` moves an orbiting or trailing camera over a shoulder: right, up and back.

With `walls` on, an orbiting or trailing camera never goes through a collider of its `layers`. It comes nearer at once, down to `nearest` (0.4), and moves out again slowly. `size` is how wide it is while it looks for walls (0.2); keep it larger than the lens's `near`. The target's own collider does not count, but the colliders of its children do: put those on a layer that the camera leaves out. `room` is how far away the camera is now, so a game can hide the player when it is very near.

A `second` target is kept in view with the first, as for an enemy you are locked on to: the camera films the middle between them and moves back as they part, with `edge` for the room around them (1.3).

Turn an orbiting camera with `look`, here from an action [bound to the mouse](input.md#looking-around). It keeps `tilt` between `lowest` and `highest`. `ahead` is the way forward over the ground for a player who sees through it:

```
[[lathe::system ( tick )]]
void look_around ( const lathe::input& given, lathe::query < lathe::camera_rig > rigs ) {

	for ( auto [ rig ] : rigs )
		rig.look ( given.look.x, given.look.y );

}
```

Give several cameras a rig and a [`shot`](#several-cameras) each to blend from one to the next. A `shake` and a `kick` work with a rig too. To cut to the target at once, as after a door, set the rig's `held` to false.

### A player's own hands

In a first-person game the hands and what they hold are close to the eye, so they reach into walls, and a wide lens stretches them. Give each such model a `hands_3d` and make it a child of the camera, or of something under the camera:

| Field | Default | Meaning |
| --- | --- | --- |
| `field_y` | 50 | the height of its own lens in degrees, whatever the camera's is, so the hands keep their shape when a player widens the view |
| `close` | 0.35 | how much nearer to the eye it is drawn, at the same size in the picture. At 0.35 a gun that reaches 80 cm ahead stays clear of walls 28 cm away |
| `sway` | 0.5 | how much it lags behind when the view turns; 0 not at all |
| `bob` | 0.012 | how far it swings with each step, in meters; 0 not at all |
| `stride` | 1.6 | how many meters one step is |
| `casts` | off | whether it casts a shadow |

Only the camera above it draws it, so on a split screen nobody sees another player's hands floating in the air. Give the others a whole body to see, on a [layer](#what-each-camera-draws) that this camera leaves out. The scene view shows the hands where they stand, without a lens of their own.

The camera's `near` counts for hands as for anything else: what stands nearer to the eye than that is cut off. `close` does not change where, because a camera with hands moves its own `near` in by the smallest `close` of them, and only while it has any. A camera without perspective draws them as any other model. Each part of a model made of several entities needs a `hands_3d` of its own; particles, trails and lights under the hands stay where they are.

### Split screen

`view` on a `camera_2d` or a `camera_3d` is the part of the window the camera fills: left, top, width and height, each from 0 to 1. It is 0 0 1 1, the whole window, by default; two 2D cameras with 0 0 0.5 1 and 0.5 0 0.5 1 split it down the middle, and one with 0.7 0.05 0.25 0.25 is a small picture near the top right corner of what a whole camera shows. "Show camera on part of the screen" (`camera_part id=@... place=left`) sets it: `whole`, a half (`left`, `right`, `top`, `bottom`), a quarter (`top_left` and so on) or an `inset`.

The camera for the whole window is drawn first and the parts over it, by stable id, up to 15 of them. A `shot` picks and blends among the whole cameras only. Each part of a 2D scene has its own `height`, `background`, `pixels`, lights and flood light, and a `follow_2d` keeps its room to the part's own shape. With only parts and no whole camera, the rest of the window stays empty. `draw` systems run once and draw over all of it.

#### A line that comes and goes

Two players near each other can share one screen and have half each when they part. Give the first player's camera a `parting`: it measures from `first` to `second` and sets the `view` of its own camera and of the camera in `other`, in 2D and in 3D.

| Field | Meaning |
| --- | --- |
| `other` | The second player's camera |
| `first`, `second` | The two entities whose distance counts |
| `near` | Up to this many meters apart the first camera has the whole screen |
| `far` | From this many meters on each camera has half. Between the two the line moves in from the right edge |
| `settle` | Seconds until a twentieth of the way is left, at any tick rate; 0 moves the line at once |
| `stacked` | The first camera above the other instead of beside it, with the line coming up from the bottom |

While the screen is whole, only the first camera is seen, so let it keep both players in view, with a [group](#groups) in 2D for example. When one of the two entities is gone, the first camera gets the whole screen back. The line moves with the ticks, so it is the same in a replay and for every player of a networked game.

"Split screen when players part" (`camera_parting id=@... other=@... first=@... second=@...`) adds one.

### Tile maps

![A maze whose walls are a solid tile map painted from one sheet, their collision boxes outlined in green, the palette in the corner](../media/tiles.png)

A `tile_map_2d` lays its tiles out from the entity's place: tile 0, 0 has its bottom left corner there, columns run right and rows run up, each `cell` units across, all turned and scaled with the entity. Each tile holds a number: 0 is empty, and n shows cell n - 1 of the sheet, counted across the rows from the top left like a sprite's `frame`, so a sheet four across and two down offers tiles 1 to 8. Only the tiles in view are drawn, each as one crisp picture, so a map thousands of tiles across costs what fits on screen. A map is drawn at its own depth among the shapes and sprites, after a shape and before a sprite on the same entity.

`cells` is kept in the scene as one buffer: two 16-bit numbers for the columns and rows it holds, then one 16-bit number per tile, row by row from the bottom, then, when any tile is flipped, one byte per tile in the same order: 1 mirrors the tile left to right, 2 top to bottom, and 4 swaps its axes, drawn as a quarter turn. Making the map wider or taller keeps every painted tile and flip where it was, and making it smaller only hides the tiles past its edge until it grows again. Painting a cell lays its tile unflipped. The inspector shows its size, not its bytes. Maps made in Tiled or LDtk come in as tile maps through `entity_create_map` ([importing.md](importing.md#tile-maps-from-tiled-and-ldtk)).

With `solid` on, every painted tile collides in 2D physics ([physics.md](physics.md)) as part of a static body on the map's `layer`. The painted cells are merged into as few boxes as a row-by-row sweep finds, each run across a row grown down over the rows that repeat it, so a floor of any tiles is one box however long, and a body slides along it without catching on seams. Collision events name the map's entity. The scene view outlines the boxes in green when the map is selected.

A map is at most 4096 cells on a side. Drawing one costs only what is in view, and so do the shadows of its tiles, except under a sun or a [`flood_2d`](#flood-light), which reach the whole map. Two things do grow with the map. Its cells take two bytes each in memory and four letters each in the scene file, so a full 4096 by 4096 map makes a scene of 67 MB. And when a tile of a solid map changes while the game plays, the collisions of that whole map are worked out again. For a large world, or one that is dug and built in play, lay several maps of 256 to 1024 cells side by side: then a change works out only the map it is in, and the maps can be split over scenes that are loaded near the player.

#### Diamond and hexagon grids

`grid` sets the shape of a map's cells. `cell` is always the width and height of one cell, from side to side.

| `grid` | Cells |
| --- | --- |
| `square` | Rectangles in straight rows and columns, the default |
| `diamond` | Diamonds, as a floor seen from a corner: columns run up and to the right, rows up and to the left, and the bottom corner of cell 0, 0 is on the entity. For the usual two-to-one floor, make `cell` twice as wide as it is high |
| `hex_rows` | Hexagons with a point at the top, each odd row half a cell to the right |
| `hex_columns` | Hexagons with a flat top, each odd column half a cell up |

A tile's picture is drawn as large as its cell. Set `art` when the picture is larger, such as a wall or a tree on a diamond floor: it stands on the bottom of its cell and rises above it. Tiles farther up the screen are drawn first, so near ones cover them.

The brush, the fill, the palette and `solid` work on every grid. A solid cell that is not a rectangle collides as its own outline.

With `joined` on, a solid map collides as one outline around its tiles instead of as separate pieces, on every grid and with the shapes of a rules file. Sides that two tiles share are left out, so a body sliding along a floor or down a wall never catches where tiles meet. Only the outline is solid: a body placed inside the tiles is not pushed out. Maps made from the Entity menu have it on. In a map made by game code or in an older scene it is off, and its tiles are merged into as few boxes as possible.

For characters that find their own way through a map, see [Tile maps](navigation.md#tile-maps).

![An island of grass, woods, sand and rock in a sea, painted on hexagons](../media/tiles-hexagons.png)

![A paved court with a pool, two blocks and a wall at the back, painted on diamonds](../media/tiles-diamonds.png)

#### Tile rules

`rules` names a `.tiles` file in the game's folder. `tiles_rules id=@... path=ground.tiles` writes an empty one and has the map use it; it is text, and the editor shows a change as soon as the file is saved. It begins with `lathe tiles 1`, and each line after that is one of these:

| Line | Meaning |
| --- | --- |
| `blend "grass" edge` | Starts a set of tiles that fit themselves to their neighbors. With `edge`, the outside of the map counts as the same blend |
| `fit 5 "111" "1.1" "111" weight 3` | Tile 5 of the blend above, and the neighbors it needs: three texts for the row above, the cells beside it and the row below. `1` is the same blend, `0` is anything else and `.` is either, and the cell itself is written `.`. The first fit that matches is used; when several have the same neighbors, each cell takes one of them, more often the greater its `weight`, and always the same one in the same place |
| `join 4 14` | Tiles that count as the blend above for their neighbors but stay as painted |
| `run 9 12 rate 6` | Wherever tile 9 is painted, tiles 9 to 12 are shown in turn, 6 a second, on the game's clock |
| `turn 5 rate 10 5 5 7 8` | Wherever tile 5 is painted, the tiles after the rate are shown in turn, 10 a second: any tiles, in any order, and one written twice stays twice as long |
| `tile 3 open` | Tile 3 does not collide on a `solid` map |
| `tile 4 shape 0 0 1 0 1 1` | Tile 4 collides as this shape: 3 to 8 corners in order around it, bending one way, each an x and a y from 0, 0 at the bottom left of the cell to 1, 1 at the top right. It turns and flips with the tile |
| `place 7 "patterns/chest.pattern"` | Wherever tile 7 is painted, a copy of that pattern stands when the game plays, [below](#tiles-that-place-patterns) |
| `stamp "hut" 3 2 1 2 3 5 0 7` | A stamp for the [editor's brush](editor.md#stamps): its name, how many cells across and down, then its tiles row by row from the top, 0 for an empty cell. `odd` before the tiles marks one taken from an odd row or column of a hexagon map |

Painting any tile of a blend lays the one that fits, and the cells around it change to match. A hexagon has two neighbors above, two beside and two below in `hex_rows`, so its fits read `"11" "11" "11"`; in `hex_columns` it has three above, counting the upper left and right, none beside and three below, `"111" "" "111"`. A file with a mistake is not used, and the palette says which line is wrong and why.

#### Tiles that place patterns

A tile can stand for a whole thing: a chest, a torch with its light, an enemy. Give the tile a [pattern](editor.md#patterns) in the Tile places row of the inspector, with `tiles_place id=@... tile=7 pattern=patterns/chest.pattern`, or with a `place` line in the rules file. Then paint it like any other tile. In the editor the map shows the tile's picture, and the palette marks such tiles with a dot. When the game starts, each painted cell gets a copy of the pattern at its middle, turned with the map, and the tile's own picture is no longer drawn. The tile does not collide, unless a `tile` line gives it a shape; the copy brings its own colliders.

Each copy carries a `tile_object_2d` with the `map`, `x`, `y` and `tile` it came from. A copy belongs to the scene of its map and goes when that scene goes. When a `lay_2d` event changes the cell, the copy goes too, and a copy stands wherever the event lays a tile that places one. A copy the game takes away, such as a chest that was opened, stays away until its tile is laid again. In a network game the server places the copies and the players receive them as they do everything else. Up to 65,536 copies stand at a time, over all maps.

![Painting a vault in the scene view: the chest tile picked in the palette, dots on the four tiles that place patterns, and the chest's pattern named in the inspector](../media/tile-patterns.png)

![The same vault in the game: torches and crystals that give light, chests and pots that cast shadows, each a copy of its pattern](../media/tile-patterns-game.png)

#### Tiles in game code

A system that takes a `lathe::tiles` can read any map: `tile_at` gives the tile in a cell, `cell_of` the cell under a point of the world and `middle_of` the middle of a cell. To change a map while the game plays, send a `lathe::lay_2d` event with the `map`, `x`, `y`, `tile`, and `width` and `height` for more than one cell; tile 0 empties them. Blends fit themselves as they do under the brush.

### Lights in 2D

![Ledge at night: a dim blue global light over the level, a lamp near the hero that warms the ground below it, and a bright blue lamp around a coin above a brick platform](../media/lights-2d.png)

A `light_2d` lights everything the engine draws in 2D: shapes, sprites and tile maps. With no `light_2d` and no [`flood_2d`](#flood-light) in the world nothing changes, so an unlit game looks as it always did; as soon as there is one, the view is lit.

| Field | Default | Meaning |
| --- | --- | --- |
| `kind` | point | `point` shines all around its entity; `spot` shines in a cone along its entity's right; `area` shines from a whole box, for windows, signs and lava; `sun` shines everywhere along its entity's right; `global` lights everything evenly, and global lights add up |
| `color` | warm white | the light's color |
| `intensity` | 1 | multiplies the color |
| `radius` | 4 | how far the light reaches, in units, times the entity's scale; it is full at the light, half at half the radius and gone at the radius, along a smooth curve. For an area light it counts from the nearest side of the box; for a sun it is how long its shadows are |
| `shadows` | off | whether solid tile maps and 2D colliders cast shadows from this light |
| `height` | 1 | how far above the picture the light stands, in units times the entity's scale; it only matters for sprites with `normals` |
| `soft` | 0 | how large the light itself is, as a radius in units times the entity's scale; the larger, the softer the edges of its shadows |
| `cone` | 60 | a spot light's full angle, in degrees |
| `inner` | 40 | the angle inside the cone at full strength, in degrees |
| `size` | 2, 0.5 | an area light's box, in units times the entity's scale |
| `picture` | none | a picture in the game's folder that shapes the light in place of the smooth curve, such as a window's bars or a headlight; it covers the square the radius reaches, turns with the entity, and its color and alpha multiply the light. A sun has none |
| `code` | none | a `.shade` file that says how the light falls off and how its shadows look, [below](#light-code) |
| `own` | 0 0 0 0 | four numbers for that code to read |

The inspector shows only the fields the chosen kind uses. The scene view outlines the selected light: a circle at a point light's radius, a spot's cone with its fully lit part inside, an area light's box and how far it reaches past it, a sun as arrows as long as its shadows, and the square a `picture` covers.

![A dark room lit by a window's picture, a spot light with soft shadows behind a ball and crates, a lantern between two posts and a long pink area light](../media/lights-2d-kinds.png)

The light is gathered in a picture of its own the size of the view: cleared to the sum of the global lights, then each light added. That picture multiplies what the engine drew, so pixel art keeps its own pixels and only grows darker or brighter by the light, and lights that overlap add. All the light on a pixel together counts up to 2 in each channel, so a bright lamp can draw a sprite up to twice as bright as its picture. Game code draws after the engine, so text and other overlays it paints are not lit.

With `shadows` on, the light reaches only what it can see. The casters are every solid `tile_map_2d`, as the boxes its tiles merge into, and every `collider_2d` that is not a sensor: a box, a circle as 16 sides, a capsule with round ends. Each lit pixel looks toward the light past the caster edges that lie its way, and is shaded by the part of the light they hide. With `soft` at 0 shadows have sharp edges; above it they are sharp where they touch their caster and widen away from it. A caster is lit on its own face, so walls and floors catch the light instead of standing black against it, and a light inside a caster, such as a lamp the hero carries, is not shut in by it.

#### Shadows of sprites

![A lantern between two bare trees and an iron fence at night, its light fanning out between the bars](../media/sprite-shadows.png)

Add a `shadow_2d` to an entity to choose what casts its shadow.

| Field | Default | Meaning |
| --- | --- | --- |
| `from` | sprite | `sprite` casts from the outline of the entity's `sprite_2d`; `collider` casts from its collider or solid tiles, as an entity with no `shadow_2d` does; `none` casts nothing, for a pane of glass or a wall that should let light through |
| `tolerance` | 1 | how far the outline may stray from the sprite's edge, in pixels of its picture, from 0.25 to 64; larger is simpler and faster to light |

The outline goes around every pixel that is at least half opaque, in the frame the sprite shows, so the shadow changes with an animation and turns, scales and flips with the sprite. Parts of a picture that do not touch each cast their own shadow. Holes inside a part are filled. Each frame is traced once, the first time a light with `shadows` needs it, and again when the picture changes on disk. An outline that still has more than 64 points is simplified further until it fits.

The scene view draws the outline of the selected entity in orange.

#### Light code

![Three lights on a dark wall: the lantern falls off in flat steps and the pool on the left draws lines of water, each by its own code, and between them stands a plain cone](../media/light-code.png)

A light's `code` names a `.shade` file in the game's folder with one or both of these functions. A lamp that flickers and falls off in three flat steps, with blue shadows that keep some light:

```
float3 shine ( float3 light, light_place at ) {
	float flicker = 0.9 + 0.1 * sin ( at.time * 13.0 + at.own.x );
	return at.color * ceil ( at.share * 3.0 ) / 3.0 * flicker;
}

float3 shadow ( float3 light, float open, light_place at ) {
	return light * lerp ( float3 ( 0.15, 0.2, 0.45 ), float3 ( 1.0 ), open );
}
```

`shine` runs at every pixel the light can reach. `light` is what the light would be without code, with its falloff, cone and picture, and what the function returns is used instead. `shadow` runs after the normals of sprites have turned the light, where a light with `shadows` on looks for casters; `open` is the part of the light no caster hides, from 0 to 1, and without the function the light is multiplied by it. A function left out does what the engine does.

| `light_place` | Meaning |
| --- | --- |
| `world` | where the pixel is in the scene, in units |
| `center` | where the light is |
| `off` | the way from the light to the pixel, in units, with x along the light's right and y to the left of that, so it turns with the light |
| `far` | how far the pixel is from the light, from the nearest side of an area light, 0 for a sun |
| `reach` | the light's `radius` in units |
| `share` | 1 at the light, 0 at its reach, a straight line between |
| `cone` | how far inside a spot light's cone the pixel is, 0 to 1; 1 for other lights |
| `uv` | the place in the square the light reaches, 0 to 1, where its `picture` lies; for a sun, the place in the view |
| `color` | the light's `color` times its `intensity` |
| `time` | the seconds the game has run |
| `own` | the light's four numbers |

`light_picture ( uv )` reads the light's `picture`, or white when it has none. With code the light covers the whole square of its reach instead of the circle, so it can be any shape inside it. Light code has no values or pictures of its own to set; it reads `own`. It is always a `.shade` file: a `.wires` graph paints materials and filters, not lights.

**Write light code** under the light in the inspector, or `light_code`, writes a file with both functions as the engine has them and names it in `code`. Saving the file changes the light at once. When it has a mistake, the inspector shows the file, line and reason under `code`, and the light keeps the last code that worked.

#### Normals

A sprite whose `normals` names a normal picture is lit by the way each of its pixels faces. The normal picture is laid out like the sprite's picture, cell for cell on a sheet, and holds a direction per pixel: red from left (0) to right (255), green from down (0) to up (255), blue from flat on the screen (0) to facing out of it (255), the usual layout of normal maps in tools that draw with y up. Its alpha marks where the sprite is: pixels less than half opaque are left to whatever is behind.

`normals` can also name a height map, a gray picture where white stands above black. Give that picture the import setting [Bumps from heights](importing.md#import-settings), and the game loads it as a normal map. On a sheet, leave a clear pixel between cells whose edges differ in height.

![A flat picture of a brick wall lit from two sides, its carved sun raised by a gray height map in the sprite's Normals](../media/sprite-heights.png)

When any sprite drawn under a light layer has normals, the layer first draws the normals of every sprite on the screen, in the order the sprites are drawn, into a picture of its own; sprites without normals mark their pixels as flat. Each light then multiplies its falloff by how much a pixel faces it: the direction from the pixel to the light, the light `height` above the picture, against the pixel's normal, never below zero. A pixel marked flat gets the falloff alone, as before, so shapes, tiles and plain sprites look the same with or without normal sprites beside them. The normals turn and mirror with the sprite: a sprite turned half round or flipped left to right is lit on the side that now faces the light. Global lights are not turned.

A low `height` lights mostly the faces turned toward the light across the screen, for hard rim light; a high one lights faces turned out of the screen too, for softer, rounder light.

#### Flood light

![A room lit only by what glows in it: a round lamp, a cyan and a pink tube and a pool of lava, with soft shadows behind a post, a ledge and a ball, and red and green light coming back from the side walls](../media/flood-light.png)

A `flood_2d` lets light spread through the whole view with no baking: things that glow light what is around them, walls stop it with soft shadows, and colored things color the light that comes back from them. Put one on any entity; the one with the smallest stable id is used. It works beside `light_2d` lights or without any, and then nothing lights the view but what glows and the sky.

| Field | Default | Meaning |
| --- | --- | --- |
| `strength` | 1 | multiplies the light that spreads; at 0 none does |
| `sky` | black | the light that comes in from outside the view, on every side |
| `depth` | 0.4 | how far the light reaches into solid things before it has faded, in units, so walls catch it on their faces |
| `pixels` | 2 | the light is worked out once for this many view pixels each way, 1 to 16; more is faster and softer |
| `bounces` | 2 | 1: the light of `light_2d` lights comes back once from what it falls on; 2: glowing things' light does too, and the lights' once more. 2 costs nearly twice as much |

A `glow_2d` beside a `shape_2d`, `sprite_2d`, `tile_map_2d` or `grains_2d` makes it part of that light:

| Field | Default | Meaning |
| --- | --- | --- |
| `color`, `intensity` | white, 1 | the light it gives off, times its own colors; at 0 it gives none and only stops and returns light |
| `bounce` | 0.6 | the share of the light falling on it that it returns, times its own colors |

A glowing thing is also lit by its own `color` times `intensity`, so it shows its full colors in the dark, and that works wherever a view is lit, with a `flood_2d` or not. Glows cover each other in drawing order; something that does not glow but stands in front of a glow needs a `glow_2d` with an `intensity` of 0 to hide it. The parts of a picture less than half opaque let light through. A sprite bent by a `skin_2d` glows as its unbent picture. Solid tile maps and 2D colliders with no `glow_2d` stop light too and return half of it, uncolored; anything else lets it pass.

The light is worked out from what is in view, so a glow just outside it lights nothing; draw the sources a little inside the view or give `sky` some light. Each pixel gathers light with rays in all directions, few and close together for near things and many and far apart for distant ones, so the cost is set by the size of the view, not by how many things glow. Right beside a glow the light comes out up to an eighth brighter than exact.

## Solids and 3D cameras

![The game view drawing the room sample: a crate, a ball, a pillar and a cone on a ground plane, lit by the sun](../media/room.png)

3D scenes need no game code either. Three more built-in components drive them:

| Component | Fields |
| --- | --- |
| `mesh_3d` | `shape`: 0 a cube, 1 a sphere, 2 a plane facing up, 3 a cylinder, 4 a cone, 5 a capsule (one unit tall and half as wide), 6 a torus lying flat (one unit across and a quarter thick), 7 a card standing upright and facing +Z, for grass, leaves and signs, the others each one unit across, all about the middle; `color`; `metal`, 0 for paint, wood or stone up to 1 for bare metal; `rough`, 0 for a mirror finish up to 1 for chalk, 0.5 by default. The default is a white cube |
| `camera_3d` | `field_y`: the lens's height in degrees, 60 by default; `near` and `far`: the nearest and farthest distances drawn, 0.1 and 1,000; `background`: the color behind everything; `height`, `shift` and `view` ([below](#lenses-and-views)) |
| `light_3d` | `kind`: 0 the sun, 1 a point light, 2 a spot light, 3 an area light; `color` and `intensity`; `range`, how far a point, spot or area light reaches in meters (10); `cone`, a spot light's full angle in degrees (45), and `inner`, the angle inside it at full strength (30); `size`, the width and height in meters of an area light, or of the picture a sun repeats (1 by 1); `shape`, what an area light is ([below](#lamps)); `wide`, how wide the other lights are, for soft shadows (0, [below](#shadows)); `shade`, a picture or light profile it shines through ([below](#light-through-pictures-and-profiles)); `shadows`, whether it casts them (on); `contact`, how far it looks for small things in its way ([below](#creases-and-contacts)); `traced`, whether rays find its shadows (off, [below](#shadows)); and for the sun, `shadow_reach`, `rings`, `ring_step`, `ring_blend` and `ring_size` ([below](#shadows)). A sun, a spot light and an area light shine down their entity's -Z; a point light shines all around its entity |

The engine system `lathe_draw_meshes` runs in the draw phase before `lathe_draw_shapes`, so 2D shapes and game code draw over the 3D scene. When the scene has a `camera_3d`, the one with the smallest stable id looks down its entity's -Z with +Y up; every entity with a `mesh_3d` is drawn by its world transform (`position`, `rotation` and `scale` with its parents'), lit by the sun with the smallest stable id (a warm sun from above when there is none) and a soft sky light, with depth so nearer solids hide farther ones. Shading is physically based: each light's reflection follows the GGX microfacet model with Smith visibility and Schlick's Fresnel, so smooth surfaces show small bright highlights and rough ones broad dim ones, and metals take their color in their reflection and have no diffuse light of their own. Every surface also reflects a sky made from the ambient light, bright above and dark toward the ground, more sharply the smoother it is and more strongly at grazing angles, so metals and polished surfaces read as such without an environment picture. Models take `metal` and `rough` from their glTF materials' metallic and roughness factors. Positions are taken relative to the camera before they become 32-bit, so a world far from its origin keeps its precision. Without a 3D camera, nothing 3D is drawn.

A `material_3d` on the same entity gives a mesh or model pictures, bumps, glow and transparency from a file; see [materials.md](materials.md).

### Lenses and views

![One yard through four cameras at once: with perspective, and from above, the front and the side without it](../media/views.png)

| Field of `camera_3d` | Default | Meaning |
| --- | --- | --- |
| `height` | 0 | above 0 the camera has no perspective: the view is this many meters tall and things keep their size however far they are, as in a strategy game or a plan. `field_y` is then unused. A `flatten_3d` for this camera sets it instead |
| `shift` | 0 0 | slides the view sideways and up without turning the camera; 1 is a whole view. Upright lines stay upright, so shift up instead of looking up at a tall house. Also for a wall of screens, one camera each |
| `view` | 0 0 1 1 | the part of the window the camera fills: left, top, width and height, each from 0 to 1. `0 0 0.5 1` is the left half |

The camera for the whole window with the smallest stable id is drawn first. Cameras that fill only a part are drawn over it by stable id, up to 15 of them, for split screens, maps in a corner and views from behind. Each has its own `post_3d`, exposure, grading and [layers](#what-each-camera-draws), and each draws the scene and the sun's shadow rings around it again.

Without perspective, shadow rings are still measured from the camera, so keep it near what it shows. `wide` of `lens_3d` does nothing with `height` or `shift`.

### What each camera draws

![A yard with a map in the corner: only the map shows the colored markers over the player, the crates and the shed, and it leaves out the shed's roof](../media/camera-layers.png)

A camera draws everything unless it has a `camera_layers`, whose `draws` is the set of layers it shows. An entity says which layer it is on with a `view_layer`; without one it is on layer 0. Both work with `camera_3d` and `camera_2d`, for meshes, models, sprites, particles, trails, decals, meshes from code, tile maps, shapes, ropes, cloth, soft bodies and liquids.

A map in the corner of the window takes three steps:

1. Name two layers on the Physics page of the project's settings, say `markers` and `roofs`. These are the project's 32 named layers, the same ones colliders use, but an entity's `view_layer` and its collider's `layer` are set apart from each other.
2. Give the markers over the player and the places to find a `view_layer` on `markers`, and the roofs one on `roofs`.
3. Take `markers` out of the main camera's `camera_layers`, and `roofs` out of the map camera's.

What a camera leaves out casts no shadow in its view either, so a roof hidden from the map does not darken the floor under it. Lights shine for every camera; [light layers](#lamps) choose what they light. Children do not take their parent's layer: select them all and set it once. The scene view always shows every layer.

### Shadows

The sun casts shadows while its `shadows` is on and its intensity is above zero. They are drawn as rings around the camera, each a picture of what the sun sees, so shadows are sharp close by and still there far away.

| Field | Meaning |
| --- | --- |
| `shadow_reach` | How far from the camera the outermost ring reaches to each side, 270 meters by default, from 1 to 10,000. Nothing beyond it is in the sun's shadow |
| `rings` | How many rings there are, 1 to 12 (4). Every casting solid and model is drawn once for each ring, so fewer cost less |
| `ring_step` | How many times farther each ring reaches than the one inside it, 1.1 to 16 (3) |
| `ring_blend` | The share of a ring, in from its edge, over which it fades into the next, 0 to 1 (0.15). The last ring fades to full light the same way; 0 changes over at a line |
| `ring_size` | The width and height of each ring's picture in texels, 256 to 4096 (1024). Twice the size makes shadows twice as sharp for four times the memory: 32 MB for up to four rings at 1024, 64 MB for up to eight and 96 MB for more; 128, 256 and 384 MB at 2048 |

The defaults reach 10, 30, 90 and 270 meters, with 2 cm to a texel in the innermost ring and 53 cm in the outermost. For a small room, a shorter `shadow_reach` makes every shadow sharper.

For a large world, use more rings and a smaller step. With `shadow_reach` 1280, `rings` 8, `ring_step` 2 and `ring_size` 2048, the rings reach 10, 20, 40 and so on up to 1280 meters. Beyond the first ring a texel is then one to two pixels wide on a 1080 screen, so shadows look about as sharp far away as close by. With four rings and a step of 3, the innermost would have to reach 47 meters, and shadows close by would be nearly five times as coarse. Things less than half a texel in radius cast no shadow in the fifth ring and beyond, where it would only flicker. The far rings rarely have to be drawn again, since [still things are kept](#shadows-that-stand-still).

A ring is drawn again only when something that casts [changes inside it](#shadows-that-stand-still) or the camera has gone 32 of the ring's texels from where it was drawn, 65 cm in the innermost ring and 17 meters in the outermost, so still scenery costs its shadows once.

![A colonnade in low sun with the sun's shadow settings in the inspector: shadows run sharp from the nearest column and carry on down both rows](../media/shadow-rings.png)

Each ring slides only in steps of 32 texels as the camera moves, so shadow edges hold still, and takes in casters up to twice its reach toward the sun, at least 100 meters. A point reads sixteen samples of its ring, weighted by how near they are, for a soft edge without steps. Each is compared with where the surface itself would be at that sample, so round and steep surfaces do not shade themselves.

Point, spot and area lights cast shadows too while their `shadows` is on. They share a second map, 2048 texels a side and 4096 when many lights need it: a spot light takes one place in it, looking down its cone with a little room to spare, and a point or area light takes six, one for each side of a cube around it. A place is 128 to 1024 texels wide, wider the larger its light stands in the picture, so 1024 far spot lights or 170 point lights can cast shadows at once. A place is drawn again only when its light or something in its light moves. An area light's shadows are cast from its middle and softened by its size. The nearest lights get places first, and a light that no longer fits goes without shadows that frame. Each place keeps the distance from its light to the nearest surface, so the view compares distances rather than depths, nine samples a point, with the point nudged along its surface by a little more the farther it is from the light.

Real shadows are sharp where a thing meets the ground and soften away from it, because the light is not a point. An area light's shadows do so by its `size`; give the others a `wide`, in meters for a point or spot light and in degrees for the sun, whose real width is 0.53. A soft shadow looks up sixteen places for what stands in the way and how far off it is, then reads 32 places spread as wide as the shadow is soft there, so it costs more than a sharp one; 0, the default, keeps them sharp. In very wide shadows the 32 steps can show, and behind two things at different heights the softness is that of their average.

![Sunlight through two windows: the patches on the floor and the edge across the stand are straight, and no light leaks in along the ceiling](../media/sunlit.png)

Turn on `traced` on the sun and rays find what stands between each pixel and the sun instead. Shadows then stay sharp right where a thing meets the ground, small things keep theirs, and with a `wide` they soften as the real sun's do, however wide it is. Each pixel sends one ray a frame, toward another point of the sun each time, and the frames settle into a smooth edge. Things farther than `shadow_reach` from the camera cast none. This needs a graphics card that traces rays and a quality level whose `rays` is over 0; otherwise the sun draws its shadow pictures as before. People and other models bent by bones cast them in the pose of the frame, and so do cloth, soft bodies, poured liquid and things that sway in the wind. The liquid in a glass and materials with holes cast through the shadow pictures too, and fog and see-through things always use them.

`traced` works on point, spot and area lights as well. Rays go to points all over the light, a rectangle, disc, tube or ball as its `shape` says or a ball as wide as its `wide`, so the shadow of a long tube is sharp along it and soft across it, which shadow maps only guess at. The three nearest lights whose light reaches into the picture get a ray each in every pixel, beside the sun. All others share three more: each pixel weighs the lamps that reach it by how much light they would bring, picks three by chance, bright ones more often, and the frames and pixels around it settle the rest. So the number of rays stays the same for four lamps or a hundred, and each lamp casts its own colored shadow. Where very many lamps of about the same strength meet, their shadows come out a little softer than they are. [Fog](#light-in-fog), glass, liquid and mirrors still read the shadow maps of these lamps, which are drawn at a quarter of the width for it. The [project setting](simulation.md) `lamp_crowds` turned off leaves all but the nearest three to their shadow maps. A light uses its shadow map too when its `casters` differ from those of the traced sun, or of the nearest traced light when there is no traced sun. When the camera moves on to other lights, only the new ones start over. In mirrors and in light thrown on by `spill_3d`, traced lights keep their shadow maps, so they still take their places there.

![A workshop at night lit by a tube, a paper lantern and a spot light, all traced: the tools, the ladder and the slats of the chair cast whole, clean shadows](../media/lamp-rays.png)

### Lamps and shadows nobody sees

Before shadows are drawn, Lathe looks at what they are for, with nothing to set up:

- A lamp whose whole reach is out of view, or behind the 64 boxes that [hide things](#detail-of-far-models), takes no shadow picture and lights no pixel. The lamps that are left share the room for shadow pictures, so theirs can be finer.
- A point light has six shadow pictures, one for each side. The sides that light nothing in view are not drawn.
- When a shadow picture has to be drawn again because something in it moved, only what can throw a shadow into view is drawn into it: a tower behind the camera with the sun at its back is, one with the sun in front of it is not. A picture in which nothing moves is drawn whole once and kept, so turning the camera costs nothing.
- A lamp whose reach is less than 3 pixels on the screen fades, and is gone at 1.5.

Only the last one changes what the camera sees, by a few faint pixels. `shadow_culling`, `lamp_culling` and `lamp_fading` in the [project settings](simulation.md) turn them off. Of the others none works in a view with a `surround_3d` or a `flat_mirror_3d`, or where rays are traced, since those show what the camera does not. The [profiler](profiler.md) counts the casters and lamps that were left out.

### Lighting only what is seen

Lighting a pixel costs the most, so Lathe finds out first what each pixel shows. `depth_first` draws solid things as depth alone, and then lights only what lies at that depth. Where the graphics card [culls](#detail-of-far-models), that depth is there already and is used again. With 4 lamps or more in view, 8 things that stand still, or 2 that move, are enough to start it. With `depth_first 0` the depth still serves to hide things, but the picture is drawn without it.

`triangle_ledger 1` goes further, for scenes with many small triangles. Lathe writes down for each pixel which triangle it shows, sorts the picture into tiles of 8 by 8 pixels by the triangles in them, and lights each triangle once in each tile. It covers built-in shapes that stand still, are solid and share their draws; everything else is drawn as before, on top. It needs a graphics card with tables of pictures. It is off by default, for two reasons:

- It keeps 8 more bytes for each point of a pixel: 28 MB at 2560 by 1440 without `anti_aliasing`, and 8 times that with 8 points.
- Corners are placed exactly instead of on the fine grid a graphics card rounds them to, so a few pixels, mostly at the edges of shadows, come out slightly different.

Both are in the [project settings](simulation.md). The [profiler](profiler.md) counts the tiles that were lit by triangle.

### Shadows that stand still

One falling crate would make every wall and tree around it cast its shadow again in each frame. Lathe keeps a copy of each shadow picture with only the things that stand still in it, for the rings of the sun and for the shadow pictures of lamps. While something moves there, the copy is put back and only what moves is drawn over it. A ring or lamp that nothing moving reaches is not touched at all.

A thing counts as still once it has not moved, turned or changed its look for eight frames. When it starts to move, or comes to rest, the copies it reaches are made again and all others stay. Plants that sway in the wind count as moving where the sway is wider than a texel of the picture. When the camera moves far enough for a ring to slide, that ring is drawn whole.

The copies take as much memory on the graphics card as the shadow pictures themselves: 32 MB for the sun with rings of 1024. They are made only once a scene has both still and moving things that cast. `shadow_keeping 0` in the [project settings](simulation.md) turns them off. The picture is the same either way, apart from single pixels at a shadow's edge while the camera moves. The statistics of the Game view and the [profiler](profiler.md) show how many shadow pictures were drawn, and in how many of them only the moving things.

### Materials from one table

A thing with another material normally needs a draw command of its own. On graphics cards that can pick pictures by number, Lathe puts the materials of a view into one table. All copies of a model file with all of its materials then take one command, and so do built-in shapes that stand still. Materials painted by code or a graph, cut-out leaves that let light through, liquids and pictures with unusual edges keep a command of their own. `shared_materials 0` turns the table off. The picture is the same either way, and the number of draws in the statistics shows the difference.

The list of models, what each wears and where it stands stays on the graphics card as well. Each frame Lathe sends only the parts of the list that changed: nothing at all while everything rests. When the camera moves, models change their level of detail and more is sent. The [profiler](profiler.md) shows how many bytes were sent, and for how many rows.

### Pictures within a budget

A picture of 2048 by 2048 on a crate far away covers a few pixels, and its finest levels are never read. With `picture_budget` in the [project settings](simulation.md) set to a number of MB, Lathe works out in every frame how large each picture of a material can appear, from the distance, the size and the texture coordinates of everything that wears it. When the pictures do not fit into the budget, levels that nothing can show are left out first. When a camera comes closer, they are read again from the file, two pictures a frame. While all pictures fit, all of them stay whole.

A budget that is too small even for what is seen makes all pictures a little coarser, by the same amount.

A picture always stays whole when its size on the screen is not known: in a material that is painted by code or a graph, has layers or a finish, or is cut out with `cutout`, on a decal, and on models that are animated. Pictures inside a model file and pictures of sprites do not count toward the budget. A picture that is not packed is unpacked again when it changes, which takes a moment for a large one. The statistics of the Game view and the [profiler](profiler.md) show how much was left out.

### Models within a budget

[Coarser levels](#detail-of-far-models) save triangles, but the whole model still takes its room on the graphics card. With `model_budget` in the [project settings](simulation.md) set to a number of MB, Lathe keeps a copy of the points and triangles of still models in main memory. When all models together need more than the budget, a level that has not been drawn for 60 pictures is taken off the card, with the points only it used. One level more than needed stays there, and finer ones are sent back when a camera comes closer, before the picture is drawn. While all models fit, all of them stay whole.

What is drawn is never left out to meet the budget, so a crowd of models up close can take more. A camera that jumps can show a mirror or a shadow one level coarser for one picture. Models with bones or morph targets, that are see-through, sway or are lit by baked light stay whole, and so do parts without coarser levels. Models loaded while the budget was 0 are read again, one in each picture, when they are more than it allows. The statistics of the Game view and the [profiler](profiler.md) show how much was left out.

### When the graphics card is full

When the graphics card has no memory left, Lathe puts what does not fit into main memory, where the card reads it more slowly, if the driver allows it. From then on pictures of materials are held to three quarters of what they took, and to at least 64 MB, as if `picture_budget` said so. A picture that finds no room at all is read again at half its size, and again, until it fits, and stays at that size until the graphics are opened again. The log says how many MB the pictures are held to.

### When the graphics card stops

A driver can stop, by a fault of its own, an update or a card that ran too hot. Lathe then lets go of everything on the card and opens it again, for up to ten seconds until the driver answers. The editor keeps the scene, what is not saved, the steps to undo and a running game. A shipped game goes on where it was. The window closes and opens for that. When the card stops three times in a row within ten seconds of opening, the program ends and says so. `Window > Restart graphics` (`graphics_restart`) does the same by hand.

Lathe needs a driver for Vulkan 1.3. Without one it says what is missing, in a message box on Windows and on the console elsewhere.

### Sprites in 3D

A `sprite_3d` puts a picture in the 3D scene as a card, lit by the same sun, lamps and sky as everything else, hidden by what stands in front of it and casting shadows in its own shape.

| Field | Default | Meaning |
| --- | --- | --- |
| `picture` | empty | a picture in the game's folder; empty draws a plain card in `color` |
| `color` | white | multiplies the picture |
| `size` | 1 by 1 | the card's width and height in meters, times the entity's scale |
| `pivot` | 0.5, 0 | the point of the picture that sits on the entity's place, from 0, 0 at the bottom left to 1, 1 at the top right, so by default it stands on its bottom middle |
| `facing` | flat | `flat` faces the entity's +Z and turns with it; `camera` always faces the camera, like a billboard; `upright` turns only about the up axis to face the camera, so trees and characters stay standing when the camera looks down |
| `cutout` | 0.5 | parts of the picture less opaque than this are cut away, in the view and in its shadows; 0 keeps every part |
| `shadows` | on | whether it casts shadows |
| `smooth` | on | whether the picture's pixels blend into each other up close; off keeps them hard squares, for pixel art |

A `depth_3d` beside it gives every pixel its own depth; see [mixing.md](mixing.md#depth-sprites).

Cards are drawn with the depth buffer like solids, so they sort with them correctly, and both sides show. glTF materials with `alphaMode` `MASK` cut away the same way, at their `alphaCutoff`. Pictures are read once per path and shared by every card that names them.

### Decals

A `decal_3d` lays a picture over the surfaces inside its box: a poster on a wall, a stain on a floor, painted lines on a road, bullet holes. It has no geometry of its own, so it bends around steps, pipes and curbs. Choose Entity, 3D object, decal for one lying on the ground. The picture is seen from the entity's +Z side, as a sprite's is, and lands on what lies within the box behind and in front of it.

| Field | Default | Meaning |
| --- | --- | --- |
| `picture` | empty | a picture in the game's folder; empty lays plain `color` |
| `color` | white | multiplies the picture, or the color of the material; the fourth number is how opaque |
| `size` | 1 by 1 by 0.5 | its width, its height and how deep it reaches in meters, times the entity's scale |
| `metal`, `rough` | 0, 0.8 | how it shines without a material |
| `turn` | 75 | surfaces turned further from it than this many degrees stay bare, so a poster does not smear down the side of a crate |
| `soft` | 0.2 | how gently it fades toward that angle and toward the ends of its depth; 0 ends sharply |
| `order` | 0 | where decals overlap, the higher is on top |

A `material_3d` on the same entity gives it a whole material in place of the picture, with bumps, glow and code; its pictures repeat by its `tiling`. Decals are lit, shadowed and covered by fog as the surface under them is, and take the light layers of a `lit_3d`. They lie on solid surfaces only: see-through materials, sprites drawn as light and particles are drawn over them.

A camera that shows decals draws its solid surfaces once more to find where they are; the decals after the first cost only the pixels they cover.

![An alley with a painted tag running over a drain pipe, posters on a wall and around a pillar, moss, worn road markings that climb a flight of steps, and puddles that mirror the wall](../media/decals.png)

### Particles

A `particles_3d` makes its entity an emitter of small glowing or see-through cards that always face the camera.

| Field | Default | Meaning |
| --- | --- | --- |
| `picture` | empty | each particle's picture; empty draws a soft round dot |
| `start`, `end` | white, then clear | the color at birth and at death, blended over each particle's life; the fourth number is how opaque |
| `size_start`, `size_end` | 0.3, 0.1 | its size in meters at birth and at death |
| `rate` | 20 | particles born a second |
| `life` | 2 | seconds each lives |
| `speed` | 2 | meters a second it leaves at, each a fifth faster or slower at random |
| `spread` | 25 | degrees around the entity's +Y they leave within; 180 sends them every way |
| `gravity` | 1 | meters a second squared pulling them down; below zero they rise |
| `blend` | add | `add` adds each particle's light to what is behind it, for fire, sparks and magic, lit by nothing but itself; `alpha` lays it over what is behind, lit by the scene, for smoke and dust |
| `wind` | 0 | how much of the scene's [wind](materials.md#wind) carries them: 1 for smoke, dust and snow, which take on the speed of the air within about a second, 0 for sparks that ignore it |
| `most` | 500 | at most this many alive, the oldest dropped first (4096 at the very most) |
| `playing` | on | off shows none |
| `color_over_life` | no keys | a gradient the color from `start` and `end` is multiplied by, read from its left end at birth to its right end at death, for fire that turns from yellow through red to smoke; with no keys it is white and changes nothing ([editing gradients](editor.md#editing-gradients)) |

A gradient (`lathe::gradient`) holds up to eight keys: `keys` is how many are used, `at` each key's place from 0 to 1, and `colors` each key's color. Between two keys the color is mixed evenly, before the first key it is the first key's color and after the last the last's, and the keys may be stored in any order. In a scene file a gradient is its count, then the eight places, then the eight colors: `particles_3d.color_over_life 2 0.0 1.0 0.0 0.0 0.0 0.0 0.0 0.0 1.0 0.8 0.2 1.0 0.3 0.3 0.3 0.0 ...`.

Particles keep no state: where each one is comes only from its number, the emitter's place and the play time on the fixed tick, from a random stream seeded by the entity's stable id and the particle's number. So the same moment always shows the same particles, a rewind or a replay shows them exactly as they were, and they cost nothing to keep. They move with their emitter rather than being left behind in the world. In the editor's scene view they run on the clock so you can see them before playing.

See-through things are drawn after everything solid, farthest first, without writing depth, so they show the solid scene behind them and overlap each other in the right order; cards sharing a picture and a blend go to the graphics card in one draw.

To choose the order yourself, give an entity an `order_3d`: among see-through meshes, models, sprites, particles and trails, one with a higher `order` is drawn over one with a lower, however far away they are. Without the component the order is 0.

![Three colored films crossing around a ball, on the left each film wholly over the next, on the right mixed at each pixel so every film passes behind the others where it should](../media/mixed.png)

Things are sorted whole, by their middles, so two panes that cross cannot both be right, and one may jump over the other as the camera moves. Set `see_through` to `mixed` in the camera's `post_3d` to weigh them at each pixel instead: the nearer a surface is there, the more of the mixed color is its own, and the order things are drawn in, `order` included, no longer matters. How much of the scene behind shows is exact; the mixed color is an estimate, best for smoke, sparks and thin panes, while a few strongly colored panes look truer sorted. Glass and liquids are still sorted, and drawn before the mixed things; things that add light come last. A graphics card that cannot blend two pictures differently at once keeps sorting.

### Sound in 3D

A `sound_3d` plays a WAV, AIFF, FLAC, MP3, Ogg Vorbis or Opus file from where its entity stands, heard by every active `listener_3d`, or, when there is none, from the 3D camera with the smallest stable id (from the origin facing -Z when there is no camera either).

| Field | Default | Meaning |
| --- | --- | --- |
| `clip` | empty | a sound file in the game's folder ([below](#sound-files)), of any rate, which the mixer resamples |
| `volume` | 1 | how loud, before distance |
| `pitch` | 1 | how high and how fast it plays, so 2 is an octave up and half as long |
| `near` | 1 | within this many meters it plays at full volume |
| `far` | 40 | beyond this it is silent |
| `loop` | on | plays again from the start (or the file's loop points) when it ends |
| `playing` | on | off stops it; turning it on again starts it over |
| `bus` | empty | the bus of the game's mixer file it plays through ([sound.md](sound.md)); empty, or a name the file does not have, is the master bus. Changing it moves the playing sound without starting it over |
| `falloff` | inverse | how it loses level past `near`: `inverse` as one over the distance, 6 dB each time it doubles; `linear` in a straight line to nothing at `far`; `square` as one over the distance squared, 12 dB each time; `curve` by the keys of `levels` |
| `levels` | no keys | a curve of up to eight keys, 0 at the sound and 1 at `far`, edited as [a graph in the Inspector](editor.md#editing-curves); with no keys the level holds up to `far` |
| `cone_inner`, `cone_outer` | 360, 360 | the sound faces its entity's -Z: inside the inner cone, in degrees across, it is at full level, and it falls in a line to `cone_level` at the outer one. 360 has no cone |
| `cone_level` | 0 | the level outside the outer cone, from 0 to 1 |
| `doppler` | 0 | how much motion bends its pitch: 1 as real sound does, at 343.2 m/s unless the scene has [air](#air-and-walls), 0 not at all, more for effect |
| `priority` | 0 | when more sounds play than are mixed, higher ones are kept first, then louder ones |
| `speed` | 1 | how fast it plays, from 0.25 to 4, at the same pitch. At most 16 voices are stretched this way at once; past that a sound's pitch goes along with its speed |
| `walls` | 0 | how much the colliders between it and the listener muffle it: 0 not at all, 1 as heavy as real ones, 0.5 half as many decibels |
| `air` | 1 | how much of the scene's [air loss](#air-and-walls) it takes |
| `echoes` | 1 | how much the [room's echo](#rooms-that-echo) takes from it |
| `paths` | 0 | how loud it is by [a way round](#ways-round-walls) when a wall stands between, from 0, not heard that way, to 1, as a real sound is |

With `inverse` and `square`, over the last fifth of the way to `far` a sound also fades the rest of the way to nothing, so it never cuts off with a click. It is panned by how far to the listener's right or left it is, at equal power, so it keeps its loudness as it crosses the middle. Volume and pan glide over a few milliseconds each frame, so moving sounds do not crackle. The motion that bends its pitch is taken from where the sound and the listener stand from frame to frame, settled over a twentieth of a second; a move faster than sound counts as a jump, not a speed. A sound that does not loop plays once; set `playing` off and on to play it again. The engine system `lathe_hear` keeps this up to date in the draw phase, so sound never changes what happens on the tick.

Game code plays one-off sounds with `sounds.play ( "coin" )`, which plays `sounds/coin.wav` from the game's folder, centered and not placed in the world. Every sound goes through Lathe's own mixer (`src/sound`), at most 64 voices mixed out of 256 playing, the quietest kept silent but in step, into the system's sound device at its own rate and channels. The game's mixer file shapes the mix: buses, sends and voices, see [sound.md](sound.md). The editor plays sound only while you play the game in its own window; fed runs never open the sound device.

A `listener_3d` hears from where its entity stands, with `volume` (1) and `active` (on). A game with one view needs none. A game that splits the screen gives each view's camera or player one, up to eight: a sound is then heard as the listener that hears it loudest does, so a sound beside one player is not turned down for being far from the other.

### Air and walls

Real air takes the high tones off a far sound, and a wall lets the low ones through. Both work on three bands, split at 500 Hz and 4 kHz, that add up to the sound itself when nothing is lost.

An `air_3d` on any one entity gives the scene its air: `temperature` in degrees Celsius (20), `humidity` in percent (50), `pressure` in kilopascals (101.325) and `loss` (1), which scales what it takes away. The loss follows ISO 9613-1, so 200 meters at 10 degrees and 70 percent take about 24 dB off the high band and next to nothing off the low one. The temperature also sets the speed of sound that `doppler` uses. Game code may change these as the weather turns. A scene with no `air_3d` loses nothing.

A sound with `walls` above 0 is muffled by every 3D collider between it and the listener, except sensors, its own collider and any collider that either stands inside. What a wall takes follows from its weight: each doubling of its density, its thickness along the way or the tone's frequency takes 6 dB more. A `surface_3d` beside the collider says what it is made of:

| `kind` | kg in each cubic meter |
| --- | --- |
| `stone`, also without a `surface_3d` | 2400 |
| `brick` | 1800 |
| `wood` | 600 |
| `plaster` | 800 |
| `glass` | 2500 |
| `metal` | 7800 |
| `earth` | 1600 |
| `water` | 1000 |
| `cloth` | 100 |

`density` above 0 takes the place of the kind's. Two centimeters of wood take 23 dB off the low band and 53 off the high one, and 30 centimeters of stone 58 and 88. Five rays half a meter apart are averaged, so a thin post hardly dulls a sound and one that steps behind a corner fades. The colliders are read twenty times for each second of play, and only while a sound that asks for it is in earshot.

### Ways round walls

A sound with `paths` above 0 that has a collider between it and the listener is also heard round it: through a doorway, over a fence, past the end of a wall. Lathe looks for the way in half meter steps among the scene's 3D colliders and pulls it tight round the corners. The sound then comes from the last corner on the way, as loud as its distance along the way makes it. It loses 10 log ( 3 + 20 N ) decibels for bending, 30 at most, where N is how many half waves the way is longer than the straight line, so the high tones bend least. What the wall itself lets through is added.

A way longer than the sound's `far` is not looked for. Openings must be at least half a meter wide. A sound's first search is made as it starts; after that each is looked for again every tenth of a second, over a few frames, so a door that opens or shuts is heard within a moment. Use it with `walls`: a sound that walls do not muffle has no need of a way round.

### Rooms that echo

A scene with an `echoes_3d` on any one entity echoes as its colliders say: a cave rings on, a carpeted room does not. Lathe sends rays out from a point, lets them bounce, and works out how long the place rings in each of three bands, how far sound runs between its walls and how loud the echo is beside the sound itself. Each `surface_3d` soaks up its share: stone and metal little, wood more of the low tones, cloth and earth most of the high ones. Rays that leave the scene are lost, so a yard echoes less than a hall and a field not at all.

| Field | Starts as | Meaning |
| --- | --- | --- |
| `mode` | baked | `baked` reads the scene's echo points; `live` traces from the listener as the game plays, 64 rays at first and 8 each frame, so a level that changes echoes as it stands |
| `level` | 0 | decibels added to every echo |
| `bus` | the master | the bus of the mixer file that the echo plays on |

In the editor, Entity and Echo point (`echo_point_create`) makes an entity with an `echo_point_3d`, and for the first one in the scene the `echoes_3d` too. Put one in each room, then choose Entity and Bake echoes (`echoes_bake`), which traces 1024 rays from every point as one step and keeps the seconds each band rings (`low`, `middle`, `high`), the `span` in meters and the `level` in decibels. These can be changed by hand afterward. The game blends the points by how near they are; one behind a wall hardly counts.

Every sound in the world gives to the echo by its `echoes` field (1), dulled by the walls in between. With several listeners, the first one's place echoes. The same echo is an effect for any bus, `room`: see [sound.md](sound.md).

### Ambience

An `ambience_3d` gives a place its background: wind over a field, the hum of an engine room, now and then a bird. It is heard in full inside its shape and fades as the first listener walks away from it.

| Field | Starts as | Meaning |
| --- | --- | --- |
| `shape` | box | `box` turned as its entity is, `ball`, or `everywhere` for the whole scene |
| `size` | 10, 4, 10 | the box in meters; a ball is as wide as the first |
| `edge` | 3 | how many meters outside the shape it takes to fade out |
| `fade` | 2 | the most a level moves is all the way in this many seconds, so stepping through a door does not cut |
| `volume` | 1 | the level of all its layers |
| `priority` | 0 | where places overlap, a higher one is heard over a lower one: a cave of 1 inside a forest of 0 hushes the forest. Equal ones share |
| `active` | on | whether it is heard |

What is heard are its layers: an `ambience_layer_3d` on the same entity and on any of its children.

| Field | Starts as | Meaning |
| --- | --- | --- |
| `clip`, `bus` | none | the file, and the bus of the mixer file it plays on |
| `kind` | bed | `bed` loops all the time, read from the file as it plays, as music is; `shot` plays now and then; `field` is a bed recorded in every direction, [below](#recorded-fields) |
| `volume` | 1 | its level |
| `every_least`, `every_most` | 5, 20 | a shot waits for a random time between these seconds |
| `near`, `far` | 5, 20 | a shot comes from a random side and from this many meters away, softer the farther |
| `pitch_swing` | 0.1 | how far a shot's pitch may stray, a tenth up or down |

A bed goes on from where it is when another place, or the next scene, has the same file on the same bus, so walking from one forest scene to the next does not start the wind over.

### Recorded fields

A microphone with four or more capsules records a place from every direction at once: the surf ahead, the road behind, gulls above. Played as a layer of the kind `field`, everything in it stays where it is while the listener turns. Turning the layer's entity turns the whole recording; its place does not matter.

The file is AmbiX, as most such microphones and stations write it: 4 channels for the first order, 9 for the second and 16 for the third, in ACN order with SN3D levels. More channels tell directions apart more sharply. An older recording in the W X Y Z order (FuMa) has to be converted first. A file of 9 or 16 channels is also a field when it is played as music or by name, with its front ahead of the listener.

A field is made for the speakers the game plays through, those above included, and is as loud as a placed sound on any of them. On [headphones](sound.md#headphones) every direction in it passes the head as a placed sound does. Up to four fields at a time do; more are heard as from two speakers.

### Sound files

| Ending | Read |
| --- | --- |
| `.wav` | 8, 16, 24 and 32-bit samples, 32 and 64-bit floats, A-law, mu-law, the 4-bit IMA and Microsoft adaptive kinds, and MP3; the loop of a `smpl` chunk. Samples of 12 or 20 bits are read from the whole bytes they are kept in. Files a program was still writing, which do not tell their size, and the RF64 and BW64 kinds for long recordings are read too |
| `.aif`, `.aiff`, `.aifc` | 8 to 32-bit samples in either byte order, 32 and 64-bit floats, A-law, mu-law and Apple's 4-bit IMA; the loop between the marks its instrument names |
| `.flac`, `.oga` | 4 to 32 bits and up to 8 channels, on their own or in Ogg pages. Every frame's checksum is checked, and a file with a damaged frame or a missing end is refused |
| `.mp3` | Layer III of MPEG-1, 2 and 2.5 at 8 to 48 kHz, mono and stereo, any bit rate, free format too. The silence an encoder adds at both ends is left out when the file says how long it is; a damaged frame plays as silence |
| `.ogg` | Vorbis, as told below |
| `.opus` | Opus in Ogg pages, as told below |
| `.mid`, `.midi` | Notes, played by the instruments of an `.sf2` file beside them ([sound.md](sound.md#songs-in-midi-files)) |
| `.mod`, `.s3m`, `.xm`, `.it` | Tracker modules: notes with their own samples ([sound.md](sound.md#songs-from-trackers)) |

A file is read by what it holds, so one with the wrong ending still plays.

### Ogg Vorbis

Lathe reads Ogg Vorbis itself (`src/sound/formats/ogg`, `src/sound/formats/vorbis`), as the Vorbis I specification lays it out: the Ogg pages, each checked by its CRC and left out when it is damaged; the three headers; codebooks with their Huffman trees and lookup tables; floor 0 and floor 1 curves; residues of types 0, 1 and 2; channel coupling; and the inverse MDCT, done as a quarter-size complex FFT, with the window slopes and overlap between long and short blocks. A file decodes whole when it loads, to the last frame its final page counts, so the mixer plays it like a WAV. Anything that takes a sound file takes an `.ogg`: a `sound_3d`'s `clip`, `sounds.play`, importing and the Content view. A file that is cut short plays what is there; a damaged header is refused with a reason.

### Opus

Lathe reads Opus itself (`src/sound/formats/opus`), as RFC 6716 lays it out with the corrections of RFC 8251, in the Ogg pages of RFC 7845: speech, music and the two together, every band from narrow to full, packets of 2.5 to 120 ms, padding, and the changes between all of these inside one file. It always plays at 48 kHz, whatever the recording had. One and two channels, surround up to 7.1 and up to 64 channels without places of their own are read; ambisonic files are refused. The loudness the file asks for is applied, the silence an encoder adds at both ends is left out, and `LOOPSTART` with `LOOPEND` or `LOOPLENGTH` loop as they do in Ogg Vorbis, counted at 48 kHz. A lost or damaged packet is filled with a fading guess from the sound before it. As a sound it is unpacked whole when it loads; as [music](sound.md#music) it is read from the file as it plays.

Lathe writes Opus too, when a sound's import settings [keep it as Opus](importing.md#import-settings): the kind made for music at every sound band the recording has, in frames of 20 ms, at about 64 to 192 kbit a second in stereo. It does not write the speech kind, which is for calls below about 32 kbit a second: speech is written the way music is.

On Windows the sound device is the preferred output in the sound settings. On Linux Lathe talks to PulseAudio or PipeWire (through PipeWire's PulseAudio socket) itself: the server named in `PULSE_SERVER` if that is set, otherwise the one in `$XDG_RUNTIME_DIR/pulse/native`, and the output follows the server's default sink when it changes. On both, [a change of output](sound.md#speakers-and-devices) while the game plays moves the sound without a break. With no sound server running, it plays straight to the first ALSA device in `/dev/snd`.

### Sky

Add a `sky_3d` to any entity to put a sky behind the scene in place of the camera's background color; with several, the one with the smallest stable id is used.

| Field | Default | Meaning |
| --- | --- | --- |
| `top` | deep blue | the color straight up |
| `horizon` | pale blue | the color at the horizon |
| `ground` | brown gray | the color straight down |
| `intensity` | 1 | how bright all three are |
| `sun_size` | 1 | the sun's disc across, in degrees, drawn in the sun light's color thirty times brighter than white so it blooms; 0 hides it |
| `light` | 0.5 | how much of the sky lights surfaces |
| `turn` | 0 | degrees the picture turns about the up axis |
| `picture` | empty | a panorama in the game's folder to use in place of the three colors: Radiance `.hdr` (Lathe's own reader, `src/image/hdr`, with its run-length lines) or OpenEXR `.exr` for real light levels, or PNG, JPEG, TGA or BMP |

A picture is an equirectangular panorama, twice as wide as it is high, its middle column looking down -Z and its top row straight up. When it is read, it is cut down to at most 4096 wide, sent to the graphics card in half floats with a full chain of smaller copies, and boiled down to nine spherical-harmonic colors that hold how much light reaches a surface from each way it can face. Surfaces then take their sky light from those colors, so a bright sun in the picture lights the side facing it. For reflections Lathe makes five more copies when it reads the picture, each blurred the way a surface of one roughness scatters light, from 0.25 to 1 (the GGX distribution most material files are made for). A smooth surface mirrors the picture itself, and rougher ones blend between those copies. With a picture the sun disc is not drawn; the picture has its own. Without a picture:

The sky is drawn first in each 3D view, from each pixel's direction: from the horizon up toward `top` and down toward `ground` by the square root of how far it points up or down, so the horizon band stays narrow. The same sky then lights everything: surfaces take its color from the directions they face, from `top` for a floor to `horizon` for a wall, times `light`, and reflections show it spread by the same distribution, sharp on smooth surfaces and wide on rough ones, so polished metal mirrors the sky.

How strongly a surface reflects, by angle and roughness, comes from a table worked out once, and light that bounces more than once inside a rough surface is kept rather than lost: a white ball in an even sky of the same brightness cannot be told from the sky behind it, metal or not. Without a `sky_3d` a soft gray sky lights the scene as before. Both the scene view and the Game view show the sky.

### Atmosphere

![A wooded valley at noon under a deep blue sky that pales toward the horizon](../media/noon.png)

Add an `atmosphere_3d` to the entity that has the `sky_3d`, or choose Entity, 3D object, Sky and weather, Open air, and the sky is worked out from the air the sunlight comes through instead of three colors: blue by day, red around a low sun, dark once it has set. Turn the sun light and the sky, the light it casts and what shiny things mirror all follow.

| Field | Default | Meaning |
| --- | --- | --- |
| `blue` | 1 | how much clear air there is; less is a thin, dark sky, more a pale one with redder sunsets |
| `haze` | 1 | how much dust and moisture hangs in the lowest air; more whitens the horizon and widens the glow around the sun |
| `ozone` | 1 | how much ozone there is, which keeps the sky overhead blue at dusk |
| `height` | 0 | meters above the sea of the world's zero height; the camera's own height is added |
| `tint` | true | whether the sun light on things is dimmed and reddened by the air as well |

Of the `sky_3d`, `intensity` multiplies the whole sky, `ground` is the color of the land beyond the horizon, `sun_size` (0.53 is the real sun's) and `light` work as before, and `top`, `horizon`, `turn`, `nits` and `picture` are not used. For a sky as strong as the real one beside its sun, set `light` to 1.

The numbers are Earth's: air that thins by e every 8 kilometers and haze every 1.2, a band of ozone around 25 kilometers up, 100 kilometers of air in all over a round planet. Each pixel of the sky adds up the light sent its way at 32 places along its view, both straight from the sun and after bouncing on through the air. How much sunlight reaches each place, and how much light bounces around there, come from a table made when `blue`, `haze`, `ozone` or `ground` changes. The sky's light and the copies that shiny things mirror are made again only when the sun has moved by 0.03 of a degree or the air has changed. The air colors the sky, not the space between the camera and the things in view; add a `fog_3d` for that.

### Day and night

![The same valley at five past seven on a June evening: the sun just behind the hill, the sky orange around it and blue overhead](../media/evening.png)

![The valley on the evening of March 3 under a full moon and stars](../media/night.png)

Add a `day_3d` to the entity with the sun light, or choose Entity, 3D object, Sky and weather, Day, and the sun stands where it does at a date, an hour and a place on Earth, whatever way the entity is turned. At night the moon takes its place, and the stars turn about the pole. It works best with an [atmosphere](#atmosphere), whose sky follows; the three colors of a plain `sky_3d` stay as they are.

| Field | Default | Meaning |
| --- | --- | --- |
| `year`, `month`, `day` | 2026, 6, 21 | the date, from 1901 to 2099 |
| `hour` | 12 | hours on the clock when play starts; 13.5 is half past one |
| `zone` | 0 | hours the clock is ahead of UTC |
| `latitude`, `longitude` | 40, 0 | degrees north of the equator and east of Greenwich |
| `north` | 0 | degrees north is turned from -Z toward +X |
| `pace` | 0 | seconds on the clock in each second of play: 0 stands still, 1 is real time, 60 makes a day last 24 minutes |
| `moonlight` | 0.02 | how strongly the full moon lights things, as a share of the sun; the real one is 400,000 times weaker |
| `moon_size` | 0.52 | the moon's disc across, in degrees; 0 hides it |
| `stars` | 1 | how bright the stars are; 0 hides them |

The hour follows the play clock, so it stops with it, and the same tick always has the same sky. The scene view shows the hour play starts at. The sun is right to about a hundredth of a degree and the moon to about a third, from the short series astronomers publish for both. The moon shows the phase the sun gives it, and pales by day. When the sun is 11.5 degrees under the horizon the scene's one sun light, with its shadows, becomes the moon's, from nothing up to `moonlight` at 15 degrees, less when the moon is not full. The stars come out from 5 degrees under and are all there at 13. They are scattered at random, as many of each brightness as in the real sky, but do not form its constellations.

### Clouds

![Broken clouds with gray undersides over green islands, some in the sun and some in the clouds' shadow, with the clouds' fields in the Inspector](../media/clouds.png)

Add a `cloud_3d` to any entity, or choose Entity, 3D object, Sky and weather, Clouds, and clouds with depth fill a layer of the sky. The sun lights them through one another and the sky lights them from around, so they have bright edges toward the sun, gray bottoms and red undersides at dusk. They need no picture. With several, the one with the smallest stable id is used.

| Field | Default | Meaning |
| --- | --- | --- |
| `color` | white | what light becomes in them |
| `cover` | 0.5 | how much of the sky they fill: 0 is clear, 1 is overcast |
| `uneven` | 0.5 | how far `cover` differs from place to place, which leaves banks and gaps; it does nothing at 0 and 1 |
| `density` | 0.03 | how thick they are: a view of 1 / `density` meters loses 63% of what is behind it |
| `ragged` | 0.5 | how torn their edges are |
| `height` | 1500 | meters above the world's zero height at which they begin |
| `thick` | 1000 | meters from their flat bottoms to the highest tops |
| `size` | 2000 | meters from one large cloud to the next |
| `reach` | 80000 | meters from the camera by which they have faded into the sky |
| `wind` | 8 0 | meters a second they move toward +X and +Z |
| `shadow` | 1 | how far they keep the sun from what is below them |
| `steps` | 64 | in how many steps each line of sight is looked through, 8 to 256; more is smoother and slower |
| `over` | true | whether they also hide solid things inside and behind them, which draws the solid things once more; off is faster when nothing comes near them |
| `mirrored` | true | whether shiny things mirror them and the sky lights the scene through them |

The layer bends with a round Earth, so clouds sink to the horizon. The camera may fly through it and above it. Light that bounces on inside a cloud is estimated, not traced. The clouds follow the play clock, the same tick always has the same sky, and a `fog_3d` covers them at their distance. They are worked out at half the picture's size. See-through things count as being where the solid thing behind them is. Their shadows drift over the ground and cut the shafts of a `beam_3d`, reach out to six times `size` around the camera, and are gone when the sun is within 3 degrees of the horizon. Flat cameras show none.

With `mirrored` the sky around the camera is drawn with its clouds into a picture of 512 by 256 points, and from it come the sky in mirrors, metal and water and the light in the shade: gray under a closed cover, brighter and whiter under broken clouds. It is seen from the camera, so a mirror far away shows the clouds above the camera, and it holds no fog. The picture is drawn again only after the clouds, the camera, the sun or the sky have moved or changed enough to see it. The profiler calls that `sky with clouds`. Without a `sky_3d` there is none.

### Fog

![A wooded valley at sunrise filled with fog, thick around a church below and thinning up the hills, glowing around the sun](../media/fog.png)

Add a `fog_3d` to an entity, or choose Entity, 3D object, Sky and weather, Fog, and far things fade into it. The fog is as thick as `density` says at the entity's height and thins above it, so raising the entity raises the fog. With several, the one with the smallest stable id is used.

| Field | Default | Meaning |
| --- | --- | --- |
| `color` | pale blue gray | what far things fade into |
| `density` | 0.02 | how thick it is at the entity's height: a view of 1 / `density` meters loses 63% of what is behind it |
| `halves` | 10 | meters up until it is half as thick; 0 makes it the same at every height |
| `start` | 0 | meters from the camera that stay clear |
| `most` | 1 | how much of a far thing it may hide |
| `sun` | 0 | how brightly it glows toward the sun, in the sun light's color |
| `focus` | 8 | how close to the sun that glow stays; higher is narrower |
| `haze` | 0 | how much lights and far shapes go soft inside it, 0 to 1 |
| `haze_spread` | 0.5 | where that softness goes: near 0 tight around things, near 1 far |

The thickness is added up along the whole way from the camera to each point, so a valley fills while the hills above stay clear. The sky and the background are covered the same way: fully at the horizon, and less the higher you look when `halves` is above 0. See-through materials, sprites in the scene and particles are covered at their own distance, and light that is added is only dimmed. Lights show in the fog with a `beam_3d`.

![A street at night in thick fog with haze: the nearest lamps and windows are sharp, the ones farther down the street glow and lose their edges](../media/soft-fog.png)

With `haze` above 0 the fog scatters what is seen through it: a street lamp far down the road gets a wide glow and a far roof loses its edge, by as much as the fog hides it, while things in front of the fog stay sharp and give none of their light away. How deep a pixel is comes from the solid things in it, so a particle or a pane in front of far fog softens with what is behind it. Flat cameras fade without softening.

### Light in fog

![A workshop with sun falling through its windows in shafts, a cone of light under a hanging lamp and mist over a grate](../media/light-in-fog.png)

Add a `beam_3d` to any entity, usually the fog's, and the sun and the lamps light the fog they shine through: shafts under a roof, a cone under a street lamp, a glow around a lantern. What casts a shadow cuts it out of the light. With several, the one with the smallest stable id is used.

| Field | Default | Meaning |
| --- | --- | --- |
| `sun` | 1 | how brightly the sun shows; 1 is what the fog's `density` gives |
| `lamps` | 1 | the same for point, spot and area lights |
| `forward` | 0.4 | how much of the light goes on the way it came, from -0.9 to 0.9: above 0 fog is brightest when you look toward the light, 0 is the same all around |
| `reach` | 80 | meters from the camera within which light shows |
| `steps` | 32 | in how many steps each line of sight is looked through, 4 to 128; more is smoother and slower |

A `mist_3d` is fog in one place: steam over a grate, a cloud of dust, a bank over a pond. Choose Entity, 3D object, Sky and weather, Mist. It fills a box or a ball that its entity places, turns and scales, and is lit by the sky, the sun and the lamps, with or without a `beam_3d` or a `fog_3d`.

| Field | Default | Meaning |
| --- | --- | --- |
| `shape` | box | `box` or `ball` |
| `size` | 4 2 4 | width, height and depth in meters |
| `color` | white | what light becomes in it |
| `density` | 0.3 | how thick it is: a view of 1 / `density` meters loses 63% of what is behind it |
| `soft` | 0.5 | meters inside its edge over which it thickens |
| `uneven` | 0.5 | how far it breaks into puffs; 0 is even |
| `puffs` | 1.5 | meters from one puff to the next |
| `drift` | 0.2 | meters a second the puffs move through it |

Mist shows within `reach` too, 80 meters without a `beam_3d`, and up to 64 are drawn. Both are worked out at half the picture's size and laid over it along the edges of solid things. See-through things are covered as if they were as far as the solid thing behind them. Flat cameras show neither.

### Colors and light

A color in a component, a picture or the color picker is an sRGB color, the way screens and paint programs store it. Before anything is lit in 3D it is turned into linear light, where two lamps add up to the light of both and half the light is half the number, and the finishing pass turns the result back into sRGB for the screen. So a surface in full white light shows the color you picked, and one that gets half the light shows as about 73% of full brightness, not 50%, as in a photograph. `intensity` is an amount of light and is used as it is.

Pictures that hold colors are read the same way: sprites, a model's color and glow, and a PNG, JPEG, TGA or BMP sky. Normal maps, metal and roughness, and occlusion are plain numbers, and an `.hdr` sky is already linear light. The colors a model file gives its parts are taken as linear light, as glTF defines them. 2D drawing and 2D lights work on the stored colors, so pixel art keeps its exact values.

### Open water

Add a `water_3d` to any entity, or choose Entity, 3D object, Sky and weather, Water, and there is water at the entity's height: a sea to the horizon, or with a `size` a lake or a pond. Its turn and scale do not count.

| Field | Default | Meaning |
| --- | --- | --- |
| `color` | dark teal | what deep water looks like where light falls on it |
| `clear` | 6 | how many meters down it can be seen into |
| `size` | 0 0 | meters across along X and Z about the entity; 0 0 goes on to the horizon |
| `height` | 0.6 | meters from the bottom to the top of its larger waves; 0 is a still surface |
| `length` | 24 | meters from one large wave to the next |
| `direction` | 0 | where the waves go, in degrees: 0 along +X, 90 along +Z |
| `spread` | 0.5 | how far waves stray from that direction: 0 all go one way, 1 every way |
| `steep` | 0.6 | how sharp the tops of waves are |
| `ripples` | 0.5 | how strong the small ripples are that only turn the light |
| `foam` | 0.5 | how much foam steep waves leave |
| `shore` | 0.6 | up to what depth foam lies where water meets something, in meters; 0 lays none |
| `speed` | 1 | how fast waves go; 1 is as fast as real ones |
| `seed` | 0 | another number gives other waves of the same kind |

Twenty-four waves of different lengths run through each other, long ones faster than short ones as in the sea. The surface is a grid around the camera with cells of half a meter near it and wider ones farther out. Waves too short for a cell are left out of its shape but still turn the light, and those smaller than a pixel make the surface rougher instead, so the sun lies on far water as a broad shine and does not flicker.

What lies under water shows through it, bent, and takes on the color of the water the longer the way to it is. Water casts no shadow and takes those of other things. A camera under the surface sees through colored haze up to the sky in a round window above, and the surface around that window is dark. The haze takes the place of the scene's `fog_3d` as long as the camera is under water.

To let things float, add a `force_zone_3d` of the kind `water` to the same entity, without a collider ([force zones](physics.md#force-zones)). Bodies then ride the very waves that are drawn, inside its `size` where it has one. Give it a `drag` of 1 or 2, or they bob for long. A body is lifted by one flat piece of the surface fitted to where it is, so build a ship longer than a wave from several bodies.

The waves depend only on the fields and the tick, so they are the same on every computer. A script asks for them:

```cpp
float above = lathe::water_height ( sea, place.x, place.z, now.number * now.step );
```

It gives the meters above or below the entity's height. `water_make` once and `water_at` many times is faster for many places. A script that changes `height`, `length`, `direction` or `speed` while the game runs changes the waves at once, and `speed` moves them to another place in their course, so change these where nobody looks.

### Post effects

![The room sample through a camera with post_3d: a filmic curve, bloom around the brightest surfaces and a soft vignette, with the camera's Post 3D fields in the Inspector](../media/post-3d.png)

Every 3D view is lit into a half-float picture first, so light brighter than white is kept, and a finishing pass turns it into the picture on screen. Without more, the finishing pass only cuts light at white, which is the look of a camera with nothing on it. Add a `post_3d` to the camera's entity to shape it:

| Field | Default | Meaning |
| --- | --- | --- |
| `exposure` | 0 | stops of light added (1 doubles, -1 halves) before anything else |
| `tone` | neutral | the curve from light to screen: `none` cuts at white; `neutral` leaves everything below about 0.76 as it is and rolls highlights smoothly toward white, keeping hues; `filmic` is the ACES film fit, with more contrast and white reached at about 7; `true_hue` rolls off like `neutral` but fades to white without turning the color, so a bright blue lamp does not go violet and fire does not go yellow |
| `bloom` | 0.3 | how strongly light above the threshold glows into its surroundings; 0 turns bloom off and skips its passes |
| `bloom_threshold` | 1 | the brightness, after exposure, where glowing starts, with a soft knee half as wide |
| `vignette` | 0 | how much the corners darken, 0 to 1 |
| `saturation` | 1 | 0 is gray, above 1 more colorful |
| `contrast` | 1 | spread around middle gray |
| `anti_aliasing` | `samples_4` | how many points of a pixel tell what covers it: `aliased` (one), `samples_2`, `samples_4`, `samples_8`, `supersample`, which shades four pixels for each one shown, or `temporal`, which gathers samples over several frames |
| `see_through` | `sorted` | how see-through things are put over each other: `sorted`, farthest first, or `mixed`, weighed at each pixel; see [Particles](#particles) |
| `smoothing` | 1 | how much stair-stepped edges are smoothed, 0 to 1; a camera without `post_3d` smooths fully |
| `sharpness` | 0 | how much fine detail is brought out, 0 to 1 |
| `bloom_spread` | 0.5 | where the glow goes: near 0 it stays tight around the light, near 1 it reaches far; the amount of glow stays the same |
| `bloom_color` | white | tints the glow |
| `bloom_shape`, `bloom_shape_size` | empty, 1 | a picture of the glow around one point of light, such as a star with six rays on black, and how much of the view's height it spans, up to 2; empty gives the round glow, and with a shape `bloom_spread` does nothing |
| `dirt`, `dirt_strength` | empty, 1 | a picture of smudges and dust on the glass, stretched over the view, which lights up where glow falls on it, and how strongly |
| `grain`, `grain_size` | 0, 1 | film grain over the finished picture, 0 to 1, and how wide its specks are, in pixels of a picture 1080 high; it is strongest in middle tones, leaves black and white clean and changes 24 times a second |

Bloom halves the picture six times, adding the light of each level together on the way back up with a tent filter, so a small bright spot spreads into a wide, soft glow; the first step takes only what is above the threshold and clamps very bright single pixels so they do not flicker. The curves are computed the same way on the graphics card and on the processor (`graphics::post_tone`). With a `bloom_shape` every bright point is drawn as that picture instead, however many there are, through a Fourier transform of the whole view, so the work stays the same for one lamp and for a city. The picture is stretched to a square, may be colored, and its own brightness does not matter; light outside the view adds none, so glow is weaker along the edges.

Editor handles are drawn after the finishing pass, so the gizmos keep their colors whatever the camera does. The scene view in the editor shows the scene without the camera's effects; the Game view shows them.

With samples, a pixel on the edge of a mesh mixes what each point sees while it is shaded once, so edges are smooth for little more than one sample's work. Light brighter than white is weighed down in the mix, or a bright edge would stay stepped. The edges a material's `cutout` leaves, as on leaves, grass and wire fences, are smoothed too: how opaque the picture is at each point is worked out from the pixel and its neighbors, and the points under the cutout let what is behind show through. The samples do not see other edges inside a picture, such as painted lettering; `smoothing` and `supersample` do. A graphics card without the asked count uses the next one below it. Cameras without `post_3d` and the scene view take four samples. Where a rounded surface turns too far within one pixel for its highlight to be seen whole, the highlight is widened to what the pixel covers, so it does not sparkle as things move.

`temporal` shades each pixel once, at one of eight places inside it that change every frame, and mixes the frame into the picture gathered so far, a tenth at a time once ten frames are in. Each pixel looks up where its surface was a frame ago from its depth and the camera's last place, and in a running game from how its mesh, its model or the bones of a character moved in the last tick, so what was gathered is kept while the camera and things move. What the pixel's neighbors no longer show is let go, so nothing leaves a trail, but the skin right around a joint, which moves with two bones at once, and particles are smoothed less. It smooths cutouts and thin highlights as well as edges, and starts afresh when the view changes size or time goes back. Drawn smaller than it is shown ([Resolution](#resolution)), it takes more places inside a pixel and fills in the ones between.

`sharpness`, from 0 to 1, brings out fine detail by moving a pixel away from its four neighbors, never past the darkest or brightest of them, so edges get no halos.

Smoothing is the finishing pass's own edge filter, read from the lit picture before the curve. Where the brightness of a pixel and its four neighbors differs by more than a small share, it works out whether the edge runs across or along, walks along it up to about twenty pixels each way to find where the step ends, and mixes the pixel with its neighbor by how far the pixel sits from the nearer end, so a long, nearly flat edge turns into an even ramp instead of stairs. Flat areas are left exactly as they were. It costs one pass that already runs, works the same on every graphics card, and also smooths the scene view.

### Exposure

![A dim room with a bright garden through its doorway, both showing their detail, with the camera's Exposure 3D fields in the Inspector](../media/exposure.png)

An eye or a camera opens up in the dark and closes in bright light. Add an `exposure_3d` to the camera's entity and the 3D view does the same:

| Field | Default | Meaning |
| --- | --- | --- |
| `automatic` | on | sets the exposure from the picture, so its average light shows as middle gray (18% of white) |
| `least`, `most` | -4, 4 | how many stops it may darken and brighten |
| `low_share`, `high_share` | 0.1, 0.9 | the part of the picture that counts, sorted from dark to bright; the darkest and brightest tenth are left out, so a lamp or a black corner does not swing the view |
| `brighten`, `darken` | 1, 3 | how fast the view opens up in the dark and closes in the light, a second; at 1 it covers 63% of the way in a second, and it slows down as it arrives |
| `shadows` | 0 | how much large dark areas are lifted toward middle gray, 0 to 1 |
| `highlights` | 0 | how much large bright areas are held back toward middle gray, 0 to 1 |
| `dim`, `bright` | 0, 0 | stops added to a scene that is very dark or very bright |
| `span` | 6 | how many stops from middle gray `dim` and `bright` count in full |

Set to middle gray, a night looks like an overcast day. `dim` and `bright` are the two ends of a curve that keeps them apart: with `dim` -2 and `span` 6, a scene six stops darker than middle gray shows two stops under it, one three stops darker shows one stop under it, and beyond six it stays at two. `least` and `most` hold after that.

`exposure` in `post_3d` is added on top, so use it to make a scene darker or lighter than middle gray. The view settles at once when a game starts, when another camera takes over and in the editor while the game is not running, and it holds still while the game is paused.

`shadows` and `highlights` work without `automatic` too. They look at the light around each pixel rather than the pixel itself, so a window and the dark room around it both show their detail without going flat, and they follow edges, so no glow appears around the window. Each moves an area by at most four stops.

### Color grading

![The same room graded warmer, its walls gray instead of blue and the garden golden](../media/grading.png)

Add a `grading_3d` to the camera's entity to shape the colors of its picture. A new one changes nothing until a field moves:

| Field | Default | Meaning |
| --- | --- | --- |
| `temperature` | 6500 | the color, in kelvin, of the light that should look white: 2856 for lamplight, 5500 for sun, more for shade. Below 6500 the picture gets bluer, above it warmer |
| `tint` | 0 | takes green out above 0 and adds it below, -1 to 1 |
| `red`, `green`, `blue` | itself | how much of the lit red, green and blue goes into each channel, so `red` of 0 1 0 shows green as red |
| `lift` | 0 0 0 | raises the dark end of each channel; white stays where it is |
| `gamma` | 1 1 1 | bends the middle of each channel, brighter above 1; black and white stay |
| `gain` | 1 1 1 | multiplies what is shown of each channel |
| `dark`, `bright` | middle gray | a tone laid over the dark and over the bright parts; gray changes nothing, and alpha is how strong it is |
| `balance` | 0 | what counts as bright: above 0 more of the picture, below 0 less, -1 to 1 |
| `table` | empty | a color table in the game's folder, an Adobe `.cube` file of 2 to 65 colors a side or a curve of up to 65,536 points, as grading programs save them |
| `table_share` | 1 | how much of the table's look is used |

To pick white from the picture, press the dropper in the header of the Grading 3D and click something in the Game view that should be white or gray. It reads the light there before any grading and sets `temperature` and `tint` so that it shows as gray; Escape stops. `white_pick id=@... red=1.8 green=0.8 blue=0.2` does the same for a light given in numbers.

The three circles beside the dropper show `lift`, `gamma` and `gain` as color wheels above the fields. Drag inside a wheel toward a color to add it without changing how bright the channels are together, and drag the bar under it to move all three; press either twice to set it back.

White balance and the mixer work on the light, before the `tone` curve of `post_3d`; everything else works on the picture as it is shown. The table comes last, after `saturation` and `contrast`, so it sees the colors a grading program would, and only `vignette` follows it. A table that cannot be read changes nothing.

#### Color by color

Add a `hues_3d` to change some colors and leave the rest: a greener meadow, a sky less cyan, everything gray but the reds. It has a row for `red`, `yellow`, `green`, `cyan`, `blue` and `magenta`, each with three numbers:
. how far to turn that color around the color circle, in degrees; 60 makes yellow green and -60 makes it red. how strong it is: 0 is gray, 1 as it was, up to 4. how bright it is: 0 is black, 1 as it was, up to 4

Colors in between take a smooth mix of the two rows beside them. Grays have no hue and stay, and the paler a color is, the less its brightness changes. It works on the picture as shown, after the wheels of `grading_3d` and before `saturation`, with or without a `grading_3d`.

### Lens

Add a `lens_3d` to the camera's entity to give its picture the faults and the reach of a real lens:

| Field | Default | Meaning |
| --- | --- | --- |
| `bend` | 0 | bulges the picture out like a fisheye above 0 and pinches it in below, -1 to 1 |
| `wide` | 0 | keeps things near the sides of a wide view from stretching, 0 to 1, by drawing it as on the inside of a cylinder (a Panini projection); upright lines stay straight. Useful from a `field_y` of about 70 up |
| `fringe` | 0 | parts red and blue toward the edges, in hundredths of the way from the middle to the edge at the sides; 1 is a hint |

The view always stays filled: corners stay corners with `wide`, and `bend` brings the middle nearer instead of leaving a dark edge. The lens works on the finished 3D picture, so the interface, 2D drawing and the editor's handles are not bent, and a ray sent through a pixel follows the straight view. An orthographic view has no `wide`.

### Lens flares

![A pier at sunset: the sun and a lantern each throw a glow, a ring and a streak, with discs in a row across the picture](../media/flares.png)

A `flare_3d` beside a `light_3d` draws what that light does inside a lens: a glow, a streak, a ring and a row of discs through the middle of the picture. Solid things in front of the light hide it bit by bit as they cross it. On a camera's entity it makes discs and a ring of everything bright in the picture instead, a window or a glowing sign as well as a lamp. The two may be used together.

| Field | Default | Meaning |
| --- | --- | --- |
| `strength` | 1 | how bright the whole flare is |
| `size` | 1 | how large its parts are, beside a light |
| `color` | white | multiplies its colors; a light's flare also has the light's hue |
| `ghosts` | 5 | how many discs, up to 8 |
| `spread` | 1 | how far apart the discs lie |
| `halo` | 0.2 | how bright the ring is |
| `streak` | 0.4 | how bright the line through a light is |
| `turn` | 0 | degrees that line is turned |
| `fringe` | 0.5 | how far red and blue part in the discs and the ring |
| `near` | 0.3 | meters around a light in which nothing hides it, such as its own globe |
| `threshold` | 1 | how bright a part of the picture must be to flare on a camera, white being 1 |

A spot or area light flares only toward what it shines on. A light's flare does not grow with its `intensity`; set `strength`. See-through things do not hide a light, flat cameras show no flares, and up to 32 lights may flare at once. The Scene view shows none.

### Focus

![A cup in focus on a counter, with a cup close by, a teapot and candles soft around it and far street lights spread into discs](../media/focus.png)

A camera sees everything sharply. Add a `focus_3d` to its entity and only what is as far away as the focus is sharp; things nearer and farther blur as they do in a photograph.

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | none | an entity to keep in focus, however it and the camera move |
| `distance` | 10 | meters ahead of the camera where things are sharp, when there is no `target` |
| `blur` | 1 | multiplies the blur; 1 is what a real lens gives, 0 is off |
| `most` | 0.03 | the widest a point may spread to each side, as a share of the picture's height, up to 0.1 |
| `blades` | 0 | sides of the shape bright points spread into, up to 16; below 3 it is round |
| `lens_samples` | 0 | for films and stills: draws the view from this many points of the lens, up to 128, and averages them |

The blur is that of a lens on film 24 mm high: a narrower `field_y` and a lower `aperture` in `photo_3d` (f/4 without one) give more of it. A 60 degree view hardly blurs at all, so use 20 to 35 degrees and f/1.4 to f/2.8 for a portrait, or raise `blur`.

Near things soften over what is sharp behind them, and what is sharp never bleeds into what is not. The distance comes from solid surfaces, so see-through ones blur as much as what is behind them. The blur is added before exposure and bloom, and only for a camera with perspective. The scene view stays sharp.

That blur is worked out from one sharp picture, so what a near thing hides has to be guessed. With `lens_samples` it is not: each point of the lens sees round the near thing, and glass, mirrors, sprites and particles blur by their own distance. It takes as many times longer as there are samples, so it is for recording a film or a still, not for playing. Use 32 for a slight blur and 128 for a wide one, where fewer show as separate copies. `most` does not hold it back, and temporal smoothing gives way to four samples a pixel.

The same view with the ordinary blur, then with `lens_samples` at 128:

![Reeds close to the camera, blurred from one sharp picture](../media/reeds.png)

![The same reeds averaged from 128 points of the lens, with what is behind them seen round their edges](../media/reeds-lens.png)

### Motion blur

![A red train passing a station platform: its windows are smeared along the way it goes while the bench and the column in front stay sharp](../media/motion-blur.png)

A camera freezes what moves. Add a `motion_3d` to its entity and what moves while the shutter is open is smeared along its way, so fast things read as fast.

| Field | Default | Meaning |
| --- | --- | --- |
| `blur` | 1 | multiplies the time the `shutter` of `photo_3d` is open, 1/60 of a second without one; 0 is off |
| `camera` | 1 | how much of the camera's own motion blurs the view, 0 to 1. Lower it where fast turns should stay readable |
| `most` | 0.04 | the longest blur, as a share of the picture's height, up to 0.05 |
| `steps` | 16 | places looked at along a blur, 4 to 64 |

The blur depends on the shutter and not on the frame rate. A mesh or model blurs by the way its entity moves, turns and grows from tick to tick, which needs `smooth` in the project's time settings. Each bone of a character adds its own, so the arm of someone who stands and waves is smeared while the body stays sharp; a character with a `stepped_3d` holds its poses and its bones add none. The camera blurs by the way it moved since the last frame, and not in the first frame after a cut to another camera. The particles of a `particles_3d` are stretched along the way they flew while the shutter was open, which turns sparks into streaks, and give off no more light for it. Sprites and see-through things blur with what is behind them.

![Sparks flying off a grinding wheel, each one drawn out into a streak along its way while the wheel's bench stays sharp](../media/sparks.png)

### Detail of far models

When a model is loaded, Lathe makes up to six coarser levels of each of its parts, each with about half the triangles of the one before, and knows how far each one strays from the whole. A camera draws the coarsest level that strays by less than a pixel, and shadows the coarsest that strays by less than half a texel of their picture, so there is nothing to set up. Levels use the model's own points: pictures, bones and morphs stay as they are, seams of the picture stay closed, and parts always meet. How far a level strays counts what bones and morphs may do to a point, so joints keep theirs longer, and how far the rim of a hole or an open edge moves.

Add a `detail_3d` to a camera to change how it chooses:

| Field | Default | Meaning |
| --- | --- | --- |
| `error` | 1 | pixels a surface may be off before a finer level is drawn. 2 to 4 saves more in a crowded scene; 0 always draws every triangle |
| `fade` | 0.25 | how long one level fades into the next, as a share of the distance where they change; meanwhile each is drawn in some of the pixels. The levels of shadows fade the same way. 0 switches at once |
| `hide` | true | whether what stands wholly behind solid boxes is left out |

Parts of 32 triangles or fewer have no levels, nor do parts whose triangles all have hard edges, and a model that sways in the wind is always drawn whole.

Copies of one model that have the same material and level go to the graphics card in one draw, each with its own place, color and numbers, and a still model outside the picture is left out. A model that plays a clip, or is bent by bones, morphs or the wind, is never left out, since it may reach into the picture from outside its box.

What walls hide is left out too, with nothing to bake or mark. In each picture the 64 boxes that fill most of it count as walls, wherever they stand and however they move, and shapes, models and people wholly behind them are not drawn; their shadows still are. Always drawn are cloth, and models that sway in the wind, whose parts move without bones, whose morph targets are at work, or whose bone weights do not add up to one. A solid `mesh_3d` cube is such a box, and a model brings up to four that fit inside it, found when it loads. That needs a closed model: every edge shared by two triangles, no holes on the side nobody sees, and at most 20,000 triangles. For any other model, put a plain cube inside it. What is see-through, has holes, sways, is bent, or is painted by code or a graph hides nothing. Mirrors and shadows still show what the camera cannot see.

That is how it works in a small scene, and on a graphics card that cannot draw from a list it made itself. From 256 things that stand still on, or 64 that move, the card does this work instead:

1. What showed in the last picture and is solid is drawn as depth alone.
2. That depth is shrunk step by step into a pyramid that knows, for any part of the picture, how far one can see there at most.
3. Every thing is tested by the card: whether it is in view, whether it covers any point of a pixel at all, and whether it lies behind what the pyramid holds.
4. Solid things that came into view are added to the depth, and what passed is drawn.

So anything solid hides what is behind it, not only boxes: models with holes and open sides, large halls, and things that move. Cloth, people, models whose parts move, morph targets and wind are left out too, each with room for how far they can reach. Nothing appears a picture late, since what was hidden is tested again in the same picture. What is see-through, or cut out by its picture, hides nothing but can be hidden.

The picture is the same either way. `card_culling 0` in the [project settings](simulation.md) goes back to the 64 boxes, and `hide` off in `detail_3d` still leaves out what is out of view. The [profiler](profiler.md) counts what was weighed and what was left out for each reason, and "Hidden things" in the list over the 3D [Scene view](editor.md) draws a box around everything left out: red for what is behind something, blue for what is too small to cover a point.

Things below other entities are laid out for the graphics card again whenever anything in the scene moves, as the engine cannot know which ones that touches. Those marked as [still](editor.md#still-and-moving-entities) are kept apart and laid out again only when they or what they are under move, so mark the walls and props of a large level.

Built-in shapes that stand still share draws even when their materials differ: all cubes of one level in the picture are one draw, whatever they wear. A material keeps a draw of its own when it is see-through, is painted by code or a graph, has layers, sets `coat`, `cloth`, `through`, `soft`, `stretch` or `glass`, or uses `edges clamp`. A graphics card without tables of pictures draws each material on its own, and the picture is the same.

![A valley of 420 boulders of 32,000 triangles each, drawn whole up close and coarser with distance](../media/detail.png)

### Pictures of far models

A forest, a crowd of houses or a field of rocks is mostly far away, where a model of thousands of triangles covers a few dozen pixels. For such models set "Picture when far away" to `small` or `large` in the [import settings](importing.md#import-settings), or `import_set files=art/oak.glb name=far value=large`.

The first time such a model is seen from far enough, the graphics card takes its picture from 144 sides all around, with its color, shape, roughness, metal, glow and how far each point lies from the camera. From then on, one flat card with the picture of the nearest side stands in for all triangles. Each pixel of the card looks up which point of the model it would see, so the picture turns with the camera, takes the light of sun and lamps and receives shadows like the model itself. The shadow it casts still comes from the triangles.

| Value | Used while the model is at most | Room on the graphics card |
| --- | --- | --- |
| `small` | 64 pixels across | 9 MB, 15 MB when it glows |
| `large` | 128 pixels across | 36 MB, 60 MB when it glows |

The change follows the `error` and `fade` of the camera's `detail_3d`: with `error` 2 the picture takes over at twice the size, with 0 never. All copies of a model far away are one draw, each with its own color.

Models with bones, morph targets or wind of their own, models that play a clip or wear a `material_3d`, and those that are down to 64 triangles at that distance keep their triangles. The card has no thickness, so a thing that stands inside the model's outline can show in front of it or vanish behind it; that is too small to see at this size. Leaves that are cut out of a picture look a little smoother than their triangles, which flicker at that size.

`far_pictures 0` in the [project settings](simulation.md) draws the triangles instead. The statistics of the 3D views and the [profiler](profiler.md) count the pictures and the triangles they stand for, and "Detail levels" in the list over the 3D [Scene view](editor.md) paints them violet.

### Very dense models

A detail level holds for a whole model, so a cliff or a scanned statue that starts at your feet and ends far away is drawn as finely as its nearest point needs. For models like that, set "Split into flakes" to `yes` in the [import settings](importing.md#import-settings), or `import_set files=art/cliff.glb name=flakes value=yes`. It is off for every model until you do.

Lathe then splits each part of 1,024 triangles or more into flakes of at most 128 triangles. Neighboring flakes are joined eight at a time, brought down to half their triangles and split again, until one or a few are left. The graphics card picks among them in every frame: each spot gets the coarsest flake that strays by less than the `error` of the camera's `detail_3d`, and in shadows by less than half a texel. The borders of a group stay as they are while it is made coarser, and a whole group changes at once, so there are no cracks between fine and coarse. Flakes out of view, too small to cover a point or behind something solid are left out one by one, so the back of a hill costs little even when its top shows.

Splitting takes a second or two for a quarter of a million triangles. It is done when the file is first loaded and kept with the model.

- Models with bones or morph targets, or that sway in the wind, keep their detail levels. So does a copy whose parts are moved by a clip.
- Flakes switch at once instead of fading.
- A view draws up to 4 million triangles of flakes, a shadow picture 2 million. When more are asked for, all flakes of that view become coarser together until they fit.
- Flakes need a graphics card that can draw from a list it made itself. On any other the model keeps its detail levels, and the Console says so for each model.
- [Shading by triangle](#lighting-only-what-is-seen) works in the same scene, but flakes themselves are lit in the usual way.

`flakes 0` in the [project settings](simulation.md) draws the usual detail levels instead. The two pictures differ by about the `error`, and with `error` 0 they are the same while there is room for every triangle. The statistics of the Game view and the [profiler](profiler.md) show how many flakes were weighed and left out. "Hidden things" shows whole models only, not single flakes.

### Resolution

A camera draws as many pixels as its picture has. Add a `resolution_3d` to its entity to draw 3D smaller and enlarge it, which a slow graphics card needs for a large screen:

| Field | Default | Meaning |
| --- | --- | --- |
| `scale` | 1 | the share of the picture's width and height that is drawn, 0.25 to 1. At 0.7 about half the pixels are left |
| `least` | 0.5 | the smallest share `rate` may bring it down to |
| `rate` | 0 | frames a second the graphics card should keep up with. The scale then moves between `least` and `scale` in steps of 0.05: down as soon as two frames in a row take too long, up a step once 30 in a row left room for it. 0 keeps the scale |
| `sharp` | 0.25 | how much edges are sharpened as the picture is enlarged, 0 to 1 |

Enlarging follows the edges in the picture, so they stay smooth lines instead of steps. With `anti_aliasing` set to `temporal` the missing pixels are gathered over the last frames instead, which brings back lines and pictures too fine for the size drawn, and the size may change without starting afresh; `sharp` then does nothing. Only 3D is drawn smaller: 2D and the interface keep every pixel. `rate` looks at the time of the graphics card alone, so a game held up by its code keeps its picture; a card that cannot measure its time stays at `scale`. The Scene view always draws every pixel, and Stats in the Game view shows the share in use when it is below 1.

![A row of fine railings before white beach huts three times: drawn whole, at half size with bars broken and blurred, and at half size filled in over frames with every bar back](../media/resolution.png)

### Trails

![Seven glowing balls thrown up from a bowl, each with a ribbon of its color along the way it came](../media/trails.png)

Add a `trail_3d` to anything that moves and it leaves a ribbon along its way that always faces the camera: the streak of a tracer, a blade or a tire, the wake of a boat, the tail of a comet.

| Field | Default | Meaning |
| --- | --- | --- |
| `color`, `end_color` | white, white and clear | the color where it is laid and the one it fades to |
| `width`, `end_width` | 0.2, 0 | meters across at each end |
| `seconds` | 1 | how long each part of it stays |
| `step` | 0.1 | meters the entity moves between two corners; smaller follows tight turns better |
| `bright` | 1 | times its colors; above 1 it blooms |
| `on` | true | whether it is being laid; turned off, what is there stays its seconds |
| `add` | false | whether it adds its light to what is behind it, as fire and sparks do |
| `picture` | empty | a picture along it, its left side where it is laid |

A trail is laid in play, each tick, so it does not depend on the frame rate, and its head follows the entity smoothly between ticks. It takes no light and casts no shadow, fog covers it, and it is sorted with other see-through things by its middle. A trail holds 512 corners and drops its oldest beyond that. Moving more than four meters in one tick counts as a jump and starts it anew.

### Lines and cables

![A terrace with strings of lights between posts, pipes along the wall, a coiled hose and a table on bent legs, all of them lines](../media/lines.png)

A `line_3d` draws a round, solid line through points: power lines, pipes, hoses, railings, a string of lights, the path of a drone. Light and shadow fall on it as on any other thing, and it takes a `material_3d`.

Create, 3D object, Cable (`entity_create_3d kind=cable`) makes one with two points. The points are the entities under it, in their order in the Hierarchy: move one to bend the line, duplicate one to make it longer, or put a lamp or a model on one to hang it there. A line follows its points as they move, so a cable can run from a wall to something that swings.

| Field | Default | Meaning |
| --- | --- | --- |
| `color`, `metal`, `rough` | light gray, 0, 0.5 | its surface, unless it has a material |
| `radius` | 0.02 | meters from its middle to its surface; the entity's scale does not change it |
| `sag` | 0 | meters the middle of each stretch hangs below a straight line, always toward the ground |
| `smooth` | false | whether it bends in a curve through its points instead of turning at each |
| `closed` | false | whether it runs from its last point back to its first |
| `sides` | 12 | flat sides around it, 3 to 64 |
| `repeat` | 0 | meters along it before a material's picture starts over; 0 keeps the picture square |
| `shadows` | true | whether it casts shadows |
| `points` | empty | points filled by a system, in meters from the entity; with any, the entities under it are left out |

The line is worked out again only when a point or a field changes. `sag` is a shape and not physics: nothing pulls on it and nothing hits it. For a rope that swings, knocks into things and can be cut, use a `rope_3d` ([physics.md](physics.md#ropes)).

### Meshes from code

![A ribbed sea shell on rippled sand, both worked out by a system and drawn from its lists](../media/shaped.png)

Add a `shaped_3d` to an entity and fill its lists from a system to draw triangles your game works out: terrain, a cable, a chart, a cut piece of wall.

```cpp
void raise ( lathe::query < lathe::shaped_3d&, const ground& > grounds, lathe::commands make ) {

	for ( auto one = grounds.begin ( ); one != grounds.end ( ); ++one ) {

		auto [ shape, of ] = *one;
		lathe::vector3 points [ 4 ] = { { -1, 0, 1 }, { 1, 0, 1 }, { 1, of.height, -1 }, { -1, of.height, -1 } };
		uint32_t corners [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		make.fill ( one.id ( ), shape, shape.points, points, 4 );
		make.fill ( one.id ( ), shape, shape.corners, corners, 6 );

	}

}
```

| List | Holds |
| --- | --- |
| `points` | where each point is, in meters from the entity |
| `corners` | three points for each triangle, counterclockwise seen from the front; when empty, every three points are a triangle |
| `normals` | one for each point; when empty they are worked out, across shared points if `smooth` is on |
| `across` | where each point is on a picture, 0 to 1 |

It takes a `material_3d` like any other mesh, or its own `color`, `metal` and `rough`, casts shadows, and is saved with the scene. `make.read ( shape.points )` gives the values back to code. The lists change at the end of the tick, and the mesh is sent to the graphics card only when something in it changed. Wrong lists are named in the Console. It has no collision of its own.

### Your own filters

![One street corner three times: as it is, drawn in ink, and on an old screen](../media/filters.png)

A filter is a `.shade` file with one function that changes the finished picture: a scan-line screen, an outline by distance, a flash when the player is hit. It gets the color of a pixel and says what it becomes:

```
float3 filter ( float3 color, filter_place at ) {
	float line = 0.75 + 0.25 * sin ( at.uv.y * at.size.y * 1.6 );
	return color * lerp ( 1.0, line, at.own.x );
}
```

Name the file in the `file` of a `filter_3d`. On a camera's entity it changes what that camera sees; on any other entity, what every 3D camera sees; and beside a `zone_3d` it comes in and out with the zone. Up to 8 filters may reach one camera.

| Field | Default | Meaning |
| --- | --- | --- |
| `file` | empty | the `.shade` file, or a graph |
| `picture` | empty | a picture the code may read |
| `own` | 0 0 0 0 | four numbers the code reads as `at.own`; scripts and animations may change them |
| `share` | 1 | how much of the filtered picture is shown over the one before it |
| `order` | 0 | filters with a lower number come first |
| `stage` | `picture` | `picture` changes what is shown, each color from 0 to 1; `light` changes the light of the scene, before glow, exposure and tone, where white may be far above 1 |

| In the code | Is |
| --- | --- |
| `at.uv` | where the pixel is, 0 to 1 from the top left corner |
| `at.size` | how many pixels wide and high the picture is |
| `at.time` | seconds the game has run |
| `at.own` | the four numbers of the component |
| `color_at ( uv )` | the color anywhere in the picture |
| `distance_at ( uv )` | how many meters in front of the camera the solid surface there is; sky is as far as the camera sees, or farther |
| `mark_at ( uv )` | the number of the nearest thing there with a `mark_3d`, seen or hidden; 0 when there is none |
| `mark_distance_at ( uv )` | how far away that thing is |
| `picture_at ( uv )` | the component's picture, as its file holds it |

A `mark_3d` with a `number` from 1 to 63 on a mesh, model or sprite lets a filter find it, even behind a wall. This one shows hidden enemies marked 1 in red and draws a line around things marked 2:

```
float3 filter ( float3 color, filter_place at ) {
	if ( mark_at ( at.uv ) == 1u && mark_distance_at ( at.uv ) > distance_at ( at.uv ) + 0.1 )
		return lerp ( color, float3 ( 1.0, 0.1, 0.1 ), 0.6 );
	float2 step = 2.0 / at.size;
	bool near = mark_at ( at.uv + float2 ( step.x, 0.0 ) ) == 2u || mark_at ( at.uv - float2 ( step.x, 0.0 ) ) == 2u || mark_at ( at.uv + float2 ( 0.0, step.y ) ) == 2u || mark_at ( at.uv - float2 ( 0.0, step.y ) ) == 2u;
	return near && mark_at ( at.uv ) != 2u ? float3 ( 1.0, 0.8, 0.2 ) : color;
}
```

![A storeroom through that filter: the two guards behind crates show through them in red, the one in the open does not, and a line runs around a gold ring](../media/marked.png)

Marked things are drawn once more when a filter reads marks, and not otherwise. See-through ones and particles are not found, and a mark belongs to its entity alone, not to its children.

A saved file is used at once, and a mistake is named in the Console while the last working code goes on. A filter reads no other pictures and has no other values. Using `distance_at` draws the solid things of the view once more. The Scene view shows no filters.

A filter can also be drawn as a [graph](materials.md#material-graphs) instead of written: `graph_new path=graphs/dusk.wires for=filter` makes one with a `filter` node, which says what the picture becomes, and shows it in the Material Graph view. Every node for numbers, shapes, vectors and patterns works in it, and the Filter group has the picture so far, the place on the screen, the distance ahead, marks and the component's picture. Name the `.wires` file in `file` like any other filter.

### Your own passes

A filter changes the picture and is done. A pass may also make pictures of its own, which other passes read by name: light blurred at half size, a mask, a trail kept from frame to frame. It is a `.shade` file with one function that says what is written at a pixel, named in the `file` of a `pass_3d`:

```
float4 pass ( filter_place at ) {
	float3 sharp = first_at ( at.uv ).rgb;
	float3 soft = second_at ( at.uv ).rgb;
	return float4 ( lerp ( sharp, soft, saturate ( distance_at ( at.uv ) * at.own.x ) ), 1.0 );
}
```

With `first` set to `light`, `second` to `soft` and `writes` left empty, that one blurs what is far, where a pass before it wrote `soft`. On a camera's entity a pass belongs to that camera; anywhere else it runs for every 3D camera, and beside a `zone_3d` only while the camera is in the zone. Up to 16 may run for one camera.

| Field | Default | Meaning |
| --- | --- | --- |
| `file` | empty | the `.shade` file |
| `picture` | empty | a picture the code may read with `picture_at` |
| `first`, `second`, `third` | empty | what `first_at`, `second_at` and `third_at` read: `light`, `picture`, or a name another pass writes |
| `writes` | empty | the name of what it makes; empty changes the frame itself |
| `own` | 0 0 0 0 | four numbers the code reads as `at.own` |
| `size` | 1 | how large a named picture is beside the frame, from 0.0625 to 1 |
| `order` | 0 | passes of one point with a lower number come first |
| `stage` | `picture` | the point of the frame where it runs |
| `keep` | false | keeps a named picture for the next frame, where the pass can read what it wrote before |

| `stage` | Runs | The frame there is |
| --- | --- | --- |
| `solid` | after solid things and the sky, before see-through things, which are drawn over what it wrote | `light` |
| `light` | after everything is drawn, before filters of the `light` stage, glow, exposure and tone | `light` |
| `picture` | once the frame is finished, before filters of the `picture` stage | `picture`; `light` can be read too |
| `shown` | last, at the size of the screen, after a picture drawn small is enlarged | `picture` |

The code has everything a filter has except `color_at`: `at`, `distance_at`, `mark_at`, `mark_distance_at` and `picture_at`. It returns four numbers; give the frame itself an alpha of 1. Named pictures hold numbers above 1 and below 0.

- **Add.** A pass is a component, so a script adds one with the entity it is on, and changes `own` and the names it reads while the game runs.
- **Drop.** A pass whose picture nobody reads is not drawn. Hiding or removing its entity takes it out.
- **Replace.** The first pass of the `picture` stage that writes the frame without reading `picture` takes the place of Lathe's own finishing: glow, exposure, tone, grading and grain are then left out, not drawn and covered. `mirror_3d`, `spill_3d` and the other effects before it go with their components.

A name lasts for the point where it is written. With `keep` it is also there at later points of the frame, and at earlier ones a frame late. A pass that reads a name nobody writes gets black, and the Console says so once. The order, the memory of the pictures and what is not needed come from a [frame graph](frame-graph.md), and each pass shows in the [profiler](profiler.md) under the name of its file. The Scene view runs no passes.

### A camera in a picture

![A guard's desk with three screens, each showing what a camera elsewhere sees: a dock, a gate, and a store in green through a filter drawn as a graph](../media/monitors.png)

A `camera_picture` beside a `camera_3d` draws what that camera sees into a picture instead of on the screen: a monitor, a scope, a rear mirror, a portrait of the player in a menu. Any picture field of a material shows it as `live:` and its name; `glow_picture "live:yard"` with a black `color` gives a lit screen.

| Field | Default | Meaning |
| --- | --- | --- |
| `name` | empty | what materials call it |
| `width`, `height` | 512 | its size in pixels, 8 to 4096; the camera sees as wide as their ratio says |

The camera has its own look: everything that goes on a camera's entity works on it, and the picture holds what comes out at the end. The pictures are drawn before the cameras of the screen, so a monitor is never a frame late, except that a camera sees its own screen as it was the frame before. Each draws the scene once more, so keep them small, or give one a [`resolution_3d`](#resolution) where it costs too much. Up to 8 work at once, and the Scene view shows them too.

### Stills

![A room lit by one panel in the ceiling: a brass ball mirrors the red and green walls, a glass ball gathers the light under it, and the colors of the walls tint what stands near them](../media/still.png)

`play_picture` with `samples` works out the light of the 3D scene by following it from surface to surface, instead of drawing it the way the game does:

```
play_picture out=hall.png width=1920 height=1080 samples=256 bounces=8
```

Light then reaches every corner it would in the real room, colored walls tint what stands beside them, metal and glass show everything around them, and shadows are as soft as their lamps are large. The camera, its exposure, bloom, focus and grading are the game's own, and what the game draws in 2D goes on top.

- `samples` is how many paths are followed for each pixel. Grain halves with four times as many: 16 shows whether the light is right, 256 to 1024 make a finished picture.
- `bounces` is how many surfaces a path may go on from. 0 gives direct light only, 2 to 4 are enough outdoors, a white room or stacked glass needs 8 or more.

The editor waits until the picture is finished, so try a small one first, or watch it clear up in the Game view instead:

![The Game view with a finished still: its bar has the width, the number of samples, how far it has come and a button that saves it](../media/still-view.png)

While the game plays, `Still` in the Game view's bar pauses it and starts a still of that moment, and `still_start` does the same with a `width`, `samples` and `bounces` of your choice. The first sample shows almost at once and the grain fades from there, while the editor stays free for other work. A second bar tells how many samples are in and how long the rest will take. Pick another width or number of samples there to start again. `Save`, or `still_save`, writes what has been gathered so far as a PNG in the game's `pictures` folder, or to the file named by `out`, finished or not. Click `Still` again to go back to the game; playing on, a step or stopping ends it too.

A still shows meshes, models in their pose, sprites, and materials with their pictures, bumps, cut-outs and glass. It leaves out particles that add light, liquids, decals, trails, fog and clouds, and a material made by code, a graph or layers shows its plain color and numbers.

### Zones
A zone changes how a camera looks while it is inside: a cold, dim cave, a hazy lens under water, a warm room. Give an entity a `zone_3d` and the components a camera would carry for the look: `post_3d`, `exposure_3d`, `grading_3d`, `hues_3d`, `lens_3d`, `crease_3d`, `spill_3d`, `mirror_3d`, `focus_3d` or `motion_3d`. What a zone has no component for stays as the camera has it.

| Field | Default | Meaning |
| --- | --- | --- |
| `shape` | `box` | `box`, `ball`, or `everywhere` for the whole scene |
| `size` | 4 4 4 | width, height and depth in meters, turned and scaled with the entity; a ball is as wide as the first |
| `soft` | 1 | meters outside the shape over which the look comes in |
| `share` | 1 | how much of the look is taken inside, 0 to 1; code can fade a zone with it |
| `order` | 0 | where zones overlap, the higher is laid over the lower |

Every number moves from the camera's value to the zone's by the share of the zone at the camera's place, so walking in fades instead of switching. What cannot be mixed, such as `tone`, changes halfway, and one color table fades out as another takes over. A part the camera does without, such as creases, grows from nothing. The camera keeps its own `anti_aliasing` and `smoothing`. Up to 64 zones may reach one camera at a time. The Scene view does not show zones: look through the camera in the Game view.

![Three bays of a hall built alike: warm outside a zone, halfway at its soft edge, and cold, dim and pale inside it](../media/zones.png)

### Quality levels

One entity with a `quality_3d` sets how much every camera of the scene spends, so a player with a slower machine can turn a game down without the scene being changed. `level` picks what is drawn, and code may change it at any time, such as from an options menu:

| `level` | 3D size | Most samples | Sun shadows | Far models | Materials | Slanted pictures | Left out |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `low` | 0.7 | 2 | half size | 4 times coarser | `low` | 2 | creases, mirrors, focus and motion blur |
| `medium` | 0.85 | 4 | whole | 2 times coarser | `medium` | 4 | mirrors |
| `high` | 1 | as asked | whole | as asked | `high` | 16 | nothing |
| `own` | `scale` | `samples` | `shadows` | `detail` | `materials` | `slanted` | what is off among `creases`, `mirrors`, `focus` and `motion`; `rays` is the finest that mirrors and bounced light send them |
| `device` | | | | | | | what the graphics card is too slow for, see [below](#levels-for-each-computer) |

A level only takes away: each camera keeps its own settings, and the size multiplies the `scale` of its [`resolution_3d`](#resolution). `temporal` stays as it is at every level, for it costs a single sample. What every level needs is compiled before the first frame, so changing it in play does not hold the game up beyond making pictures of the new sizes, and loading the scene's own pictures again where the levels keep them at other sizes. The Scene view shows everything at any level.

`Materials` is what a graph's [`quality` node](materials.md#material-graphs) and `at.quality` in [code](materials.md#painted-by-code) choose by, so a material can leave out its dearest pictures and patterns on a slower machine.

`Slanted pictures` is how many times a material's picture may be read along its length where the camera sees it at a slant, such as a road that runs into the distance. Read once, it blurs a few steps ahead, for the only smaller copy that does not flicker is too coarse; with 16 reads its lines stay clear to the end. It is 1, 2, 4, 8 or 16, and only surfaces that lean away take more than one. On a computer without a graphics card, pictures that keep their pixels are read once, because its driver would blur them.

![A courtyard between columns whose tiled floor stays clear all the way to the door, with a quality level of its own in the Inspector](../media/slanted-pictures.png)

A level can also keep a scene's pictures smaller, so they fit in the memory of a small graphics card: each time a picture is halved it takes a quarter of the room. The `group` in a picture's [import settings](importing.md) says what it is for, and `halve_world`, `halve_character`, `halve_weapon` and `halve_effect` of `own` say how many times the pictures of each group are halved, up to 4. `low` halves all but those of weapons once, for a weapon is seen up close; the other levels keep them whole. Pictures inside model files count as `world`. No picture goes below 64 pixels on its longer side, and one without smaller copies stays as it is. While views of several levels are open, pictures are as large as the finest of them asks.

#### Levels for each computer

The level `device` picks one by the graphics card the game runs on: `high` for a card with 6 gigabytes of memory of its own or more, `medium` for one with less, and `low` for one that is part of the processor and shares its memory.

To choose for yourself, make an entity with a `quality_3d` for each kind of computer and give it a `quality_for`, which says whom it is for. A game takes the first in the scene that fits the computer, and otherwise the `quality_3d` that has no `quality_for`.

| Field | Default | What it does |
| --- | --- | --- |
| `card` | `any` | `shared` for cards that are part of the processor, `own` for cards with memory of their own |
| `system` | `every` | `windows`, `linux` or `mac` |
| `name` | | part of the card's name, in any case, such as `RTX 40`; empty fits every card |
| `memory_least` | 0 | the least memory the card has, in gigabytes; 0 asks for none |
| `memory_most` | 0 | the most memory the card has, in gigabytes; 0 sets no limit |

Memory counts to half a gigabyte, for a card sold with 8 often says a little less. In the Game view, a device picked from its list sets the level instead, so you can see your game as a slower machine shows it.

### Lamps

![A ring, a capsule and a ball on plinths between a blue and an orange area light, whose shapes shine in the floor and the ball](../media/area-lights.png)

Point, spot and area lights add to the sun. A scene with no `light_3d` at all is lit by a plain white sun so its meshes can be seen; the first light put in replaces it, so a scene with lamps and no sun is lit by the lamps and the sky alone. Each fades smoothly with distance, as 1 / (1 + 8 d²) for d the share of its range, times a window that reaches exactly zero at the range, so a light never pops at its edge; a spot light also fades from `inner` to `cone`. Up to 4096 lights shine at once: the ones whose ranges come nearest the camera, the stable id breaking ties. The view is cut into 24 by 14 columns and 32 depths (thicker with distance, or even without perspective), each listing the lights that reach into it, so a point is lit only by the lists of its own cell, and many small lights cost little more than the few that overlap.

![A small town at night lit by more than 1500 lamps](../media/town.png)

The Entity menu's 3D object makes a point light (warm, 8 m, over the middle), a spot light (white, 12 m, a 50 degree cone aimed down at the middle) and an area light (white, 2 by 1 m, facing down over the middle), and the scene view marks them, showing a point light's range as three rings, a spot light's cone when it is selected and an area light's rectangle.

An area light glows over its whole surface, softly from up close and more like a point from afar, and smooth surfaces mirror its shape. Its `intensity` is how bright the surface itself is, so a larger one gives more light, and it draws nothing itself. The light falls off with distance as real light does, and fades to zero at `range` from its middle. `size` is multiplied by the entity's scale, and `shape` says what glows:

| Shape | What it is |
| --- | --- |
| `rectangle` | a window, screen, softbox or ceiling panel, `size` wide and high; it lights only what it faces |
| `disc` | the same, but round |
| `tube` | a neon or fluorescent tube along the entity's X, `size.x` long and `size.y` thick, lighting all around |
| `ball` | a globe `size.x` across, lighting all around |

Light layers choose what a light lights. A `light_3d` has a mask of sixteen layers in `layers`, all of them on to begin with; a mesh, model, sprite, tile map or particle effect is on layer 1 unless a `lit_3d` beside it says otherwise. In the inspector, click `layers` for a box to tick for each layer. In files and code it is a number added up from 1, 2, 4, 8 and so on, one for each layer. A light lights only what shares a layer with it: put a character on layers 1 and 2 (`lit_3d.layers` 3) and a rim light on layer 2 alone (`layers` 2), and the light touches the character and nothing around it. A `light_layers` on any entity gives the layers names of your own, `layer_1` to `layer_16`. The sky lights everything. A mesh a light does not light still casts its shadow in it; `casters` says which layers do, all of them unless you clear some, so a held lantern need not cast the shadow of the hand around it.

### Creases and contacts

![A courtyard whose columns, steps, crates and pots darken softly where they meet the ground and each other](../media/creases.png)

Sky light comes from all around, so it hardly reaches into a corner, under a ledge or between two crates. Add a `crease_3d` to the camera's entity to darken those places:

| Field | Default | Meaning |
| --- | --- | --- |
| `strength` | 1 | how much creases darken: 1 is the share of the sky they really lose, more exaggerates it, 0 is off; up to 4 |
| `reach` | 0.5 | how far away things still take light from a point, in meters, 0.01 to 100. They take all they can up to half of it, less beyond, and nothing past it |
| `bounce` | 0 | how much light lit and glowing things throw on what is near them: 1 is what they really throw, 0 is off; up to 4 |
| `rays_reach` | 0 | how far from the camera rays find what darkens a crease, in meters, up to 1000; 0 sends none |

Only the light of the sky darkens, never that of a lamp or the sun, which have shadows of their own.

Without rays a crease knows only what the camera sees, so its dark goes when the thing that makes it leaves the picture or hides behind another. Set `rays_reach` to 40 or so and eight short rays from each pixel find what is really there, whether the camera sees it or not. Over the last fifth of that distance the rays fade into the creases drawn without them. This needs a graphics card that traces rays and a quality level whose `rays` is over 0; otherwise the creases stay as they are without it. `bounce` still takes its light from the picture.

![A loading bay with doors, boxes, a bench and a cart that gets darker toward its back wall, under a canopy that the camera does not see](../media/creases-rays.png)

`bounce` puts light back where a crease loses the sky's: a sunlit red wall tints the floor beside it, and a glowing sign lights the wall it hangs on. Give it a `reach` of 2 to 4 meters. It takes the light from the camera's last picture, so it follows a change over a few frames, and each thing passes on what it got. A side that the camera does not see throws nothing. `strength 0` keeps the bounced light without the darkening.

![A white wall and floor with a red screen, a green cabinet and a blue sign: the wall beside the screen turns pink, and the sign lights the shadow under it](../media/thrown-light.png)

Shadow pictures miss what is smaller than their texels, so a pebble or a foot can seem to float. `contact` of a `light_3d` closes that gap: from each point the light would reach, it looks toward the light for that many meters, 0 to 10, and shades the point if something stands in the way. 0, the default, is off; 0.1 to 0.3 suits things seen up close. A thing is taken to be half of `contact` thick.

Both work from what the camera sees. Something hidden behind another thing or outside the picture neither darkens nor shades, and see-through materials do neither. With either in use, the solid parts of the scene are drawn once more, to learn how far away each pixel is and which way it faces; with both off, nothing is drawn for them.

### Bounced light

![A room lit only through its windows: sunlight on the floor and a stand warms the wall and ball beside it](../media/spilled.png)

A sunlit wall lights the shaded one across from it, a red carpet tints a white ceiling, and a glowing sign lights the ground below it. Add a `spill_3d` to the camera's entity and surfaces take the light that lit things throw at them, seen by the camera or not, and the light of the sky only from where it really is open:

| Field | Default | What it is |
| --- | --- | --- |
| `strength` | 1 | how much of that light is taken; 1 is what is really thrown, 0 turns it off |
| `rays` | 0.5 | how finely rays look for it: 1 from every pixel, 0.5 from every other across and down; 0 sends none |
| `reach` | 300 | things farther from the camera than this are left out, in meters |

Nothing is baked, and every graphics card that runs compute steps can do it. Cards made to trace rays use what they have for it. On others Lathe sorts the triangles of each thing into boxes within boxes on the card, once for a still thing and each frame for one that bends, and its shaders walk through those boxes. Up to 512 shapes a frame are sorted or fitted anew, so in a scene that has just opened some things may join a few frames later. Walking takes longer than the hardware does, so on such cards start with `rays` at 0.5.

Three [project settings](simulation.md) steer it: `own_rays` turns bounced light without the hardware on or off, `own_rays_all` lets [mirrors](#traced-reflections), creases and [traced shadows](#shadows) trace without it too, and `card_rays` turned off treats every card as if it had none, to see on your own card what others will.

Where no rays are traced, and with `rays` at 0, [rooms](#rooms-that-light-and-mirror) and the `bounce` of a `crease_3d` stand in for it; the game looks the same otherwise. Where rays do the work, the creases and rooms no longer change matte light, so both can stay in the scene for the cards that need them.

Light goes on bouncing: what a ray meets shows the light it had in the frame before when the camera saw it there. What the camera did not see gives back one bounce and its share of the sky. The light is gathered over up to 32 frames while nothing changes, and over fewer where it does, so a lamp that is switched on brightens the corners around it over the next frames and not at once.

- Rays meet cloth, soft bodies, voxel volumes, broken pieces and poured liquid that lets no light through. They do not meet see-through things and the liquid in a glass: those take the light but throw none.
- Very small, very bright glowing things light their surroundings unevenly. Put a light beside them instead.

### Baked light

Light that is thrown from thing to thing can also be worked out once, in the editor, and kept in a file. It then costs next to nothing in the game and works on every graphics card, those without rays too. Use it for buildings, streets and furniture that never move.

![A room with baked light: the sun on the floor lights the ceiling, the far wall and the stands, and the ball throws bright shapes above it](../media/baked-light.png)

1. Entity > Light > Baked light (`light_bake_create`) makes an entity with a `bake_3d`. A scene needs one.
2. Select what never moves and use Entity > Still or moving (`still_mark`), which marks it and everything under it as [still](editor.md#still-and-moving-entities). The bake gives each still mesh and model a `baked_3d`. Entity > Light > Hold baked light (`light_bake_mark`) gives the selected ones a `baked_3d` alone, without calling them still. Lamps are baked only when they hold a `baked_3d` themselves, so select them with the rest there; see [below](#lamps-that-are-baked).
3. Entity > Light > Bake light (`light_bake`) works the light out in the background; the status bar says how far it is. Stop baking light (`light_bake_stop`) ends it and leaves everything as it was. When it is done the scene shows it, as one step that Undo takes back.

| Field of `bake_3d` | Default | What it is |
| --- | --- | --- |
| `file` | | where the light is kept, inside the game's folder. Empty, the first bake names it `light/`, the scene's name and `.baked` |
| `texels` | 8 | points a meter of surface gets. Twice as many show finer shadows and take four times the time and memory |
| `samples` | 256 | rays each point looks along; more leave less grain |
| `bounces` | 6 | how often light goes on from thing to thing |
| `widest` | 4096 | the most points a picture of the light may be across |
| `pages` | 4 | the most pictures the light may take, 1 to 16. A second one is only made when the first is full. A scene that needs more than this gets fewer points a meter, and the message after the bake says how many. One of 4096 by 4096 takes 64 MB on the graphics card, and there can be eight that large, or two of 8192 by 8192 |
| `strength` | 1 | how bright it is shown |

| Field of `baked_3d` | Default | What it is |
| --- | --- | --- |
| `finer` | 1 | points beside the rest: 2 for a carved wall one stands close to, 0.25 for a far hill |
| `slot` | -1 | its place in the file, set by the bake |

What is kept is the light that comes from the open sky, from glowing things, and from surfaces that the sun and the lamps light. The light of the sun and of each lamp without a `baked_3d` stays live itself, with its shadows, so a lamp can still flicker and people still cast shadows; what it throws on from the walls stays as it was baked. Where a thing has baked light, `spill_3d`, creases and rooms add none of their own to it. Things without it, such as people, are lit by those as before.

- Only things that are still or have a `baked_3d` throw light in the bake. Mark everything that is large or bright and never moves. Turn `light` off in the `still` of a thing too small to be worth its points.
- See-through things, animated models and cloth hold none.
- A thing that is moved, turned, scaled or given another shape after the bake is drawn without baked light until the next one. Another color keeps it.
- Models need no second set of picture coordinates: the bake lays every mesh and model out flat itself.
- The file is written into the shipped game with the scene. While a game runs from its folder, a new bake is read as soon as it is written.
- `lathe do level.scene light_bake --project game.lathe` bakes without a window, for a build machine.

#### Lamps that are baked

![An archive of bookcases under 72 baked ceiling lamps, with soft shadows between the books, and a globe in the middle that the lamps light live](../media/baked-lamps.png)

A point, spot or area light with a `baked_3d` has its own light and shadows baked along with the rest. Things that hold baked light then take the lamp from the file and no longer work it out, so a hall with a hundred ceiling lamps costs what a hall with none does. Wide lamps get the soft shadows of their size.

People, doors and everything else without baked light are lit by the lamp as before, and the fog too. What is given up is on the baked surfaces: moving things throw no shadow of that lamp on them, they show no shine from it, and small bumps are lit from the front. Keep the few lamps live that people walk under, that flicker, or that must shine in a wet floor.

- The sun, and lamps with a light profile, a picture or code of their own, stay live.
- A lamp that is moved, turned or made another kind after the bake is live again, on top of the light it left in the file. Another color, strength or range shows on baked things only after the next bake.

#### Baked light for things that move

![White figures along a covered walk: warm and bright beside the sunny yard, dim and brown at the dark end, each lit by the grid where it stands](../media/light-grid.png)

People, doors and thrown things hold no baked light. A light grid gives them the light of the place they are in: it is a box of points, and the bake works out for each what comes from six sides. A thing in the box is lit by the points around it, so someone who walks from a bright hall into a dark cellar gets dark on the way.

1. Entity > Light > Light grid (`light_bake_grid`) makes an entity with a `light_grid_3d`.
2. Make its `size` fit the room or the street where things move. The Scene view shows its points while it is selected.
3. Bake the light. The points are kept in the same file.

| Field of `light_grid_3d` | Default | What it is |
| --- | --- | --- |
| `size` | 10 4 10 | width, height and depth of the box in meters, times the entity's scale; it turns with the entity |
| `apart` | 1 | meters from one point to the next. Half as many take eight times the time and memory. A grid has at most 65,536 points; a larger one gets them farther apart |

- Each point knows how far the walls around it are, so light does not come through a wall between two points. Points inside walls are left out.
- A scene can have up to 16 grids. Where two overlap, the smaller one counts, so a large rough grid can hold a fine one for a room that needs it.
- The grid holds the light of the sky, of glowing things and what surfaces throw. The sun and the lamps light moving things live, with their shadows, those with a `baked_3d` too.
- In its box a grid lights things in place of the sky and of a `surround_3d`; what they mirror still comes from those.
- Where a camera has `spill_3d`, its light is taken in place of the grid's wherever rays are traced.
- A grid that is moved or changed shows only after the next bake.

The Scene view shows the baked light by itself, and how fine it is as squares of one point each ([editor.md](editor.md#in-3d)).

### Reflections of the scene

![A wet street at night whose road mirrors the lamps, windows and signs beside it](../media/mirrors.png)

Smooth surfaces mirror the sky. Add a `mirror_3d` to the camera's entity and they mirror the scene around them too: a wet street its lamps, a polished floor its columns.

| Field | Default | Meaning |
| --- | --- | --- |
| `strength` | 1 | how much of what is found replaces the sky, 0 to 1; 0 is off |
| `reach` | 20 | how far a surface looks, in meters; a reflection fades out over the last third |
| `thick` | 0.3 | how thick things are taken to be, in meters. Raise it if thin gaps show in reflections, lower it if things leave streaks |
| `rough` | 0.5 | surfaces rougher than this mirror only the sky; they fade over to it from three fifths of it |

A reflection is found in the camera's own picture, so only what the camera sees can be mirrored, by its near side. A surface partly hidden behind something else is taken to go on behind it; what is off the picture gives way to the sky, and reflections fade toward the picture's edges for that reason. Rougher surfaces blur what they mirror, more so the farther away it is. The light comes from the frame before, moved with the camera; a first frame, or the first after a cut to another camera, is drawn twice to have it. A clear coat mirrors only the sky.

#### Traced reflections

![Glass towers and a wet street that mirror the fronts across from them and the cars behind the camera](../media/traced.png)

On a graphics card that traces rays, a `mirror_3d` also shows what the camera does not see: what is behind it, around a corner, or the far side of a thing. Rays are sent from each surface smooth enough, and what they meet is drawn with its own material, lights and shadows. Where a card has no rays, or `rays` is 0, the reflections above are all there is.

| Field | Default | Meaning |
| --- | --- | --- |
| `rays` | 1 | how finely rays are sent: 1 from every pixel, 0.5 from every other across and down, a quarter of the work; 0 sends none |
| `rays_reach` | 300 | things farther from the camera than this are left out, in meters |
| `rays_rough` | 0.4 | surfaces rougher than this send no rays; they fade over to the rest from three quarters of it |

A rough surface sends its rays a little apart in every frame. They are gathered over up to 32 frames and smoothed over the pixels around, so a reflection on brushed metal settles in the first half second after a cut. Where the reflected thing moves, the older frames are moved toward what the newest rays find, so it leaves no trail. A picture saved by a tool draws 32 frames first and is always settled.

- People and other models bent by bones or shaped by morph targets are mirrored in the pose of the frame. In a frame that poses more than two million triangles for rays, the rest are left out.
- Cloth, soft bodies, voxel volumes, broken pieces and poured liquid are mirrored in the shape of the frame, as long as no light passes through them. In a frame that shapes more than two million triangles of them for rays, the rest are left out.
- See-through things, things that add light, glass and the liquid in a glass are laid over what is behind them, the four nearest at each place. Glass in a mirror tints and blurs what is behind it but does not bend it. Particles and trails are not met by rays. They still show where the camera sees them.

![Folding screens of colored glass on a polished floor that mirrors every pane and the wall behind them](../media/traced-glass.png)

- Things with holes cut by a material, such as fences and leaves, are laid over what is behind them too, and count among the four nearest. Light that a [`spill_3d`](#bounced-light) gathers treats them as whole.
- Things that sway in the [wind](materials.md#wind) are mirrored as they lean, the nearest 1,024 of them in each view. Farther ones stand still in mirrors.
- With a [`spill_3d`](#bounced-light) on the camera, what is mirrored gets only the part of the sky's light that reaches it, and the light that the surfaces around it throw at it: a closed room is as dark in a mirror as around it. Surfaces the camera does not see throw light by the color and glow of their material alone: the light of the sun, of the sky and of one bounce more, but not of lamps.
- A mirror seen in a mirror shows the rooms and the sky, not the scene once more.
- The mirrored meshes are kept a second time on the card, for up to 240 frames after they were last near.

![A snake that sways out of a pot: the mirror behind it shows its banded back in the same pose, and its shadow bends along the sunlit floor](../media/bent.png)

![Cloth, jelly and a block of voxels in the same room: the mirror shows the sides that the sun lights, which the camera does not see](../media/sheets.png)

### Rooms that light and mirror

Without more, the sky lights and is mirrored by everything, indoors too. A `surround_3d` in the middle of a room changes that: the scene is drawn once from where it stands, all around, and what is inside its box is lit by those walls and mirrors them.

| Field | What it does |
| --- | --- |
| `size` | Width, height and depth of the room in meters. Mirrored walls sit where the box ends, so make it fit them |
| `soft` | Meters past the edge over which it gives way to what is outside. The walls the box fits, and the floor and ceiling, belong to the room; their far sides do not. Keep it thinner than the walls |
| `strength` | How far mirrors show the room, from 0 to 1 |
| `light` | How far the room lights what is inside, from 0 to 1 |
| `bounces` | How often light goes on from wall to wall, up to 8 |
| `live` | Looks around again all the time |
| `picture` | A panorama, like a sky's, to light and mirror with in place of a look around |

With a `picture` nothing is drawn around it, whatever `bounces` and `live` say: it costs one read of the file. The middle of the picture faces along the entity's arrow and turns with it. Use one for a room that is not built yet, a view from a window or a look of your own.

It looks from its own place, so stand it in the open and not inside a table. Its box turns and scales with it. Where boxes overlap, the smaller one goes first, and its soft edge shows the larger one behind it. Light through a window comes in as the window's own bright patch, and with it a red carpet tints the wall above it.

The first look is taken whole before the first frame. After that it looks again when a light, the sky or a mesh that stands still changes, and while the game is stopped also when anything else does: one of six ways each frame, so three rounds, the usual two bounces, take 18 frames. With `live` it never stops, and moving things show in mirrors a few frames late. The sixteen nearest to a camera are used. A camera that leaves out layers has a look of its own, without what it does not draw. Flat cameras have none.

![A room with a red and a blue wall lit by the sun through its windows, with the Surround 3D that fits it selected: its walls and ceiling take on the color of the floor, and a polished ball shows the windows behind the camera](../media/room-light.png)

`entity_create_3d kind=surround`, or Surround in the Create menu, makes one ten meters wide; selecting it shows its box in the scene view.

### Flat mirrors

A `flat_mirror_3d` gives a mirror on a wall, a polished floor or still water a sharp picture of the scene, with everything in it that the camera itself does not see. It works on every graphics card. The scene is drawn once more from behind the mirror, and smooth surfaces that lie on it show that picture in place of the sky, the room and the reflections above.

| Field | Default | Meaning |
| --- | --- | --- |
| `size` | 1 1 | width and height in meters, times the entity's scale. The mirror faces along its entity's arrow |
| `strength` | 1 | how far the picture replaces the other reflections, 0 to 1 |
| `away` | 3 | meters to what it mostly mirrors. Ripples and bumps in the surface bend the picture as for things this far away |
| `thick` | 0.01 | surfaces up to this many meters before or behind it take the picture, and the picture leaves out what is this near. Make it as high as the waves on water |

It draws nothing by itself: put it on a mesh whose material is smooth, a metal for a mirror and a dark or varnished one for a floor. A surface blurs the picture as it gets rougher, and past a `rough` of 0.45 fades over to the other reflections until 0.6.

Each mirror in view costs about as much as drawing the scene again, only over the part of the picture it covers. The four that cover the most are drawn; the rest, and a mirror seen in a mirror, show the rooms and the sky. A flat camera has none. Trails and lines are not mirrored.

`entity_create_3d kind=mirror`, or Mirror in the Create menu, makes a polished card one meter by two; selecting it shows its outline and the way it faces in the scene view.

![A practice room with a Flat Mirror 3D on the wall and another on the floor: the wall shows the door, the bags and the bench behind the camera, and the polished floor the balls and blocks that stand on it](../media/flat-mirrors.png)

### Real light units

A light's `intensity` is a share of full white unless its `unit` says otherwise. With a real unit it is measured the way lamps are sold and light meters read, it fades with the square of the distance, and the camera decides how bright that looks.

| `unit` | sun | point and spot | area |
| --- | --- | --- | --- |
| `Lumens` | taken as lux | all the light it gives; a narrower cone is brighter | all the light it gives; a larger panel is dimmer |
| `Candelas` | taken as lux | how strong it is in each direction | how strong it is straight ahead |
| `Lux` | the light on a surface facing the sun | the light on a surface one meter away | the light one meter away, for a small panel |
| `Nits` | taken as lux | taken as candelas | how bright the panel is |

`kelvin` gives the light the white of that temperature, multiplied by `color`, without changing how bright it is; 0 leaves the color alone. `range` still ends the light, so give a strong lamp a long one.

A `photo_3d` beside the camera holds its settings: `aperture` (the f-number, 4), `shutter` (60 is 1/60 of a second) and `iso` (100). White on the screen is 1.2 * aperture * aperture * shutter * 100 / iso nits, 1152 for the settings above, which a camera without a `photo_3d` uses too. They only set how bright real units look; `aperture` also sets how much a `focus_3d` blurs, `shutter` how much a `motion_3d` blurs, and `grain` in `post_3d` adds grain. `exposure_3d` and `exposure` in `post_3d` work on top. Plain lights, glowing materials and skies do not depend on the camera's settings, except a sky with `nits` on, whose `intensity` is its brightness in nits.

![One room lit by bulbs of 800 and 250 lumens and the dusk outside, through three cameras alike but for their iso: 200, 800 and 3200](../media/light-units.png)

| | amount | color | settings that suit it |
| --- | --- | --- | --- |
| Sun at noon | 100,000 lux | 5500 K | f/16, 1/125, ISO 100 |
| Overcast sky | 10,000 lux | 6500 K | f/8, 1/125, ISO 100 |
| Office panel | 4,000 lumens | 4000 K | f/2.8, 1/60, ISO 400 |
| Bulb in a room | 800 lumens | 2700 K | f/2.8, 1/30, ISO 1600 |
| Candle | 12 lumens | 1900 K | f/1.4, 1/30, ISO 3200 |

### Light through pictures and profiles

![A hall lit only by lamps: six downlights whose light profiles draw scallops on the walls, a lantern throwing stars over the ceiling, and leaves of moonlight on the floor](../media/lampshades.png)

A light with a picture in `shade` shines through it: window bars, leaves, stained glass, a lantern's pattern. White lets all the light by, black and clear parts stop it, and colors tint it.

| Light | How the picture falls |
| --- | --- |
| Spot | like a slide in a projector, upright as seen from the lamp and just as wide as the cone, which rounds off its corners |
| Point | wrapped all around the lamp like a panorama: the middle of the picture is the entity's -Z, the left and right edges meet behind it, the top is up |
| Area | shown on it like on a screen, upright and the right way round for whoever stands in front; the floor and shiny things near it take the colors of the nearest part |
| Sun | repeated over the whole scene, each copy `size` meters wide and high, with one centered on the sun's entity; move the entity to drift cloud shadows across the ground |

`shade` also takes an `.ies` file, the light profile makers measure for the lamps they sell (IESNA LM-63). A point or spot light then shines as strongly in each direction as the real lamp does. In a file of type C, which most are, its -Z is straight down and the file's horizontal 0 is the entity's +X. In one of type A or B, for headlamps and floodlights, -Z is the middle of the beam, +X is right and +Y is up, and angles that start at 0 are mirrored. A file with a table of tilts dims the lamp as it leans away from straight down. The profile gives the shape only. `intensity` still sets how strong the light is: candelas are those of the brightest direction, and lumens are shared out over the whole profile. A rectangle or disc area light takes a profile too: every part of it then shines by the profile instead of evenly, so a ceiling panel with a grid keeps its light off the walls. Only the half in front of it counts, and its lumens are shared out over that half. A sun, a tube and a ball do not take a profile.

A light can also shine through a picture that is made while the game runs. Give `shade` the name of a [live picture](materials.md#live-pictures), such as `live:ripples`, and a few lines of shader code or a graph paint the light: water moving on a ceiling, a flickering fire, a searchlight's sweep. The name of a [`camera_picture`](#a-camera-in-a-picture) works too, so a projector can throw what another camera sees. Colors above 1 make the light stronger there. This paints slow ripples:

```
float4 live ( float4 before, live_place at ) {
	float2 spot = at.uv * 6.28318;
	float a = sin ( spot.x * 3.0 + at.time ) + sin ( spot.y * 4.0 - at.time * 0.7 );
	float b = sin ( ( spot.x + spot.y ) * 2.0 + at.time * 1.3 + a );
	float bright = pow ( 1.0 - abs ( b ), 4.0 );
	return float4 ( float3 ( 0.25, 0.4, 0.5 ) + bright * float3 ( 1.2, 1.5, 1.4 ), 1.0 );
}
```

![An indoor pool at night: two lamps under the water shine through a live picture of ripples, which move over the tiled walls and the ceiling](../media/live-light.png)

Up to 64 different shades can be in use at once, each kept 512 by 512. A shade does not change shadows, and a file that cannot be read leaves the light as it is without one.

### Models from files

A `model_3d` draws a glTF 2.0 model in place of a solid. Its one field, `path`, names a `.gltf` or `.glb` file inside the game's folder, relative to it (`art/crate.glb`). The model is read by Lathe's own reader (`src/models/gltf`): positions, normals (made from the triangles when the file has none), texture coordinates, indices of any size or none, triangle lists, strips and fans, the node tree with its matrices or moves, turns and sizes, buffers in the file itself, in files beside it or in `data:` URIs, and each primitive's material: name, base color and its texture, metallic and roughness factors and their texture (blue for metal, green for rough, as glTF has them), the normal map with its scale, bent along the file's tangents or tangents made from the texture coordinates, the emissive color and texture, made brighter by `KHR_materials_emissive_strength`, which glow without any light and spill into bloom, and the occlusion texture with its strength, which darkens only the sky's light, as baked occlusion should. A part with `KHR_materials_diffuse_transmission` above 0 is a thin sheet, such as a leaf or a curtain, that lets a fixed share of light through; the amount and color in the file are not read. The smaller copies of a texture whose clear parts are cut out keep the share that is cut out, so grass and leaves do not thin away with distance. Each primitive is a part drawn in its texture times its base color times the entity's `mesh_3d.color`, when it has one; models cast and take the sun's shadows like solids. Textures may sit in the GLB, in a buffer, in a file beside the model or in a `data:` URI, as any picture Lathe reads ([importing.md](importing.md)), and are sent with a full chain of smaller copies so they stay smooth far away; they repeat past the edge. A file is read and sent to the graphics card once and kept, however many entities show it. Files made small are read too: accessors with sparse changes, positions, normals and texture coordinates in bytes or shorts (`KHR_mesh_quantization`), buffers packed with `EXT_meshopt_compression` or `KHR_meshopt_compression` with their filters, and meshes packed by Draco (`KHR_draco_mesh_compression`, read by `src/models/draco`: triangles listed or woven, with every way the format has of guessing values). A material's textures share one set of texture coordinates, the one its first texture names out of base color, normal, metal and roughness, glow and occlusion, scaled, turned and moved by that texture's `KHR_texture_transform`; a texture laid out by another set is left out. WebP and DDS textures are taken from their extensions when there is no PNG or JPEG beside them. A material of the older kind that says how bright its shine is (`KHR_materials_pbrSpecularGlossiness`) is worked out into color, metal and roughness, pixel by pixel when it has pictures. An unlit material (`KHR_materials_unlit`) shows its color whatever the light, unless its points carry colors, which need light to show. A mesh with many places (`EXT_mesh_gpu_instancing`) stands in each of them, up to 65,536. What `KHR_node_visibility` hides is left out, and animations of a material or a camera (`KHR_animation_pointer`) are passed over. A file that needs an extension Lathe does not read is refused with that extension's name.

![A lighthouse from a .glb file in the Game view, with its import settings and export buttons in the inspector](../media/model-file.png)

Behind the file, `path` may name what is wanted of it: `art/ship.fbx?mesh=Hull` draws only the mesh of the node `Hull`, at its place in the model, and `art/ship.fbx?mesh=Hull&mesh=Mast` two of them; `?material=Glass` draws only what has that material, and both together what has both. It works for every kind of file here, also as the `model` of a `collider_3d`, and joints and clips stay. The signs `%`, `&`, `=`, `?` and `#` in a name are written `%25`, `%26`, `%3d`, `%3f` and `%23`. A name the model does not have is told of as an error.

`path` may also name a Wavefront `.obj` file, read by `src/models/obj`. Points, texture places and normals, faces of any number of corners (split into triangles by cutting off ears, so concave ones stay right), negative indices counted back from the last one read, and `usemtl` runs are read; each material becomes one part. Faces with no normals are flat, or share smoothed normals inside a smoothing group (`s 1`). The `.mtl` files named by `mtllib` are read from beside the model: `Kd` gives the color, `d` or `Tr` its alpha, `Ns` the roughness (or `Pr` when the file has it), `Pm` the metal, `Ke` the glow, and `map_Kd`, `map_Bump` or `norm` and `map_Ke` the texture, the normal map (with `-bm` as its scale) and the glow texture, with the map options skipped and names with spaces kept. `map_Pr` and `map_Pm` are the pictures of roughness and metal and `map_d` that of opacity, each from the channel `-imfchan` names ([joined](#pictures-that-are-joined)). A material the file names but no `.mtl` defines is white. Lines, points, groups and object names are skipped.

`path` may also name an `.fbx` file, read by `src/models/fbx`: binary FBX 7.1 to 7.7, with 32- or 64-bit records and plain or zlib-packed arrays (unpacked by Lathe's own inflate), and text FBX of the same versions; and FBX 6 in both forms, whose meshes, blend shapes and takes are kept in another way. Each mesh gives its points and polygons, split into triangles by cutting off ears so concave polygons stay right, with its normals, texture places and tangents (with binormals for their handedness), each mapped by polygon corner, by point, by polygon or all the same, directly or through an index. With several UV sets the lowest-numbered is used, and v is flipped to Lathe's top-down v; normals and tangents the file leaves out are made as for glTF. Each polygon's material picks its part. Lambert and Phong materials give the color (`DiffuseColor` times `DiffuseFactor`, or the diffuse texture times the factor), the alpha (`Opacity`, else 1 minus `TransparencyFactor` times `TransparentColor`), the glow (`EmissiveColor` times `EmissiveFactor`, or the emissive texture), the roughness from `ShininessExponent` as 1 minus its square root over 10 (as Blender writes it), and the metal from `ReflectionFactor` when `ReflectionColor` is not black; what a material leaves out comes from the file's property templates. A texture is found through the file's connections: its video's embedded content first, else the file at `RelativeFilename` beside the model, else a file with the name of `RelativeFilename` or `FileName` beside the model, else `FileName` as written; of a layered texture the first layer is used; `NormalMap`, or `Bump` when there is none, is the normal map, scaled by `BumpFactor`. The materials programs use today are read by the names they are saved under: the Physical and PBR materials of 3ds Max, Stingray PBS and Standard Surface of Maya, and Arnold's in both, with their color, metal, roughness or glossiness, glow, bumps, shade and cutout as numbers or pictures; and Blender's pictures of roughness, metal and alpha. Pictures of roughness and metal are [joined](#pictures-that-are-joined). Coats, cloth and glass in them are not read. Every model in the file is a node, placed by its translation, rotation (in its rotation order, with pre- and post-rotation when `RotationActive` is on), scaling and rotation and scaling pivots and offsets; a model's geometric translation, rotation and scaling move its own points but not its children. A model's `InheritType` says how its parent's scale reaches it: before its own turn, after it, or, as Maya writes for joints that make up for their parent's scale, not at all. One mesh used by several models is drawn once for each. A mesh, light or camera is left out when its model is hidden (`Show`, or `Visibility` of it or of a model it follows). Of a detail level group only the first level is kept, since Lathe makes its own. A model that is hidden only for a part of an animation is shown all the time, and the import notes say so. The file's `UpAxis`, `FrontAxis` and `CoordAxis` with their signs are turned into Lathe's right-handed Y up with the front toward +Z, and `UnitScaleFactor` (centimeters per unit) into meters, so a Z-up file in centimeters and a Y-up file in meters give the same model; a left-handed file is mirrored and its triangles turned to keep facing out. Skin deformers bend the mesh like a glTF skin (below): each cluster's bone is a joint with the cluster's bind matrix, the four strongest of a point's weights are kept, and points no cluster names stay with the mesh's own model. A skin that asks for dual quaternions is bent by blending matrices like the others, with a note. User properties are not read. Each animation stack is a clip with the stack's name, as long as its local time span; the translation, rotation and scaling curves of its layers are sampled at their keys, and at every frame of the file's frame rate where keys are cubic, layers mix or a turn between keys passes 45 degrees, through each model's whole placing, and constant keys make a stepped clip. Cubic keys may have weighted tangents, or tension, continuity and bias. A layer above the first is added to the ones under it or replaces them, at its weight, which can have keys of its own; turns and sizes gather the way the layer says, by turning and multiplying or by summing angles and sizes, and muted layers and layers outside a solo are left out. Blend shapes become morph targets ([animation.md](animation.md#morph-targets)). A NURBS surface is split into `Step` parts between each two of its knots, with normals from its formula. A trimmed surface is cut along the curves of its boundaries, which may have any degree, weights, and open, closed or periodic knots. The outermost boundary keeps what is inside it, one within it cuts a hole, and one within the hole leaves an island. The edges of a boundary may be stored in any order and direction. The cut follows each curve to within about 1/1000 of the surface's size, and texture places, colors, skins and blend shapes given to the surface's control points are carried to the new points. A trimmed surface whose edges cross, or are given in space instead of on the surface, is left out, and the import notes tell how many were. Curves and lines on their own are not drawn, and patch surfaces are left out with a note. The program's own views in an FBX 6 file, such as Producer Front, are left out. FBX 6 keys with tension or automatic slopes slope along the line between their neighbors. A damaged file is refused with the byte or line where it broke.

`path` may also name a COLLADA `.dae` file, version 1.4 or 1.5, read by `src/models/collada`. Its nodes keep their names and places, with every way COLLADA has of placing one (matrices, moves, turns, sizes, skews and look-ats), and a node named in several places stands in each. Triangles, polygons with any number of corners, fans and strips are read; the holes of a `ph` polygon are filled. The common material's diffuse color or picture, clearness, glow and shininess are used, and the normal map exporters keep in `bump`. Skins, blend shapes and animations become what they are in glTF: straight, stepped and curved keys on any part of a node's placing or on a blend shape's weight are baked into linear keys, thirty a second where they curve, and each animation clip of the file is a clip, or all of them one clip when it has none, named after the animation they all belong to or else `Motion`. `up_axis` and the `unit` are turned into Y up and meters. Pictures are looked for where the file says, then beside the model. SketchUp and most other 3D programs write this format.

`path` may also name a USD file, `.usda` (text), `.usdc` (binary), `.usd` (either) or `.usdz` (one package with its pictures), read by `src/models/usd`. The scene is put together the way USD layers it: sublayers, references and payloads to other files with their shifts in time, inherits, specializes, variants with the choice the file makes, and prims switched off. Those files must lie in the file's folder or below it, a missing one is an error that names it, and all of them ship with the game. Nodes come from `Xform` and everything placed, in meters and Y up whatever the file uses. Meshes with their normals, texture places and `GeomSubset` parts are read, and so are cubes, spheres, cylinders, cones, capsules, planes and the copies of a `PointInstancer`. Materials are read from `UsdPreviewSurface` and, by the names of their inputs, from MaterialX surfaces: color, clearness, cutout, glow, roughness, metal, bumps and shade, with their pictures. Skeletons, skins, blend shapes and the timeline come in as one clip named `Motion`, or after the file's `SkelAnimation` when that is all that moves. Every other `SkelAnimation` in the file whose joints fit a skeleton is a clip of its own, with its own name. Cameras and lights come in as above; a panel light becomes a wide spot and a dome light is left out. Subdivision is not applied, so such a mesh is shown as its cage with smooth normals. `BasisCurves` of every basis and `NurbsCurves` with their weights become tubes, and `Points` small balls, [as below](#curves-and-loose-points), in their `displayColor` when they have no material. A `NurbsPatch` becomes [a smooth surface](#smooth-surfaces).

A `.blend` or `.kiln` file is read through Blender or Kiln, which has to be installed where the game is made ([importing.md](importing.md#blender-and-kiln-files)). A shipped game needs neither.

A `.3ds` file is read by `src/models/tds`: every mesh with its smoothing groups, texture places and materials, turned from Z up to Y up with one unit as a meter. The keyframer's parts become nodes with their names, parents and pivots, copies and dummies among them, and what moves becomes one clip named `Animation`, at 30 frames a second: moves, turns and sizes with the tension, continuity and bias of their keys, turns of more than one round, and cameras and spotlights that follow their targets, with their roll. Omni lights and spotlights come in with their color, multiplier, cone and range, and cameras with their lens; a light without a range reaches twice the size of the model, and a light that is switched off is left out. How a material shifts, repeats and turns its picture is not read, and neither are morphs, keys of a light's color or a camera's lens, and keys that are set to repeat.

A `.dxf` drawing, as text or binary, is read by `src/models/dxf`: 3D faces, solids, meshes, polyface and polygon meshes, blocks placed any number of times, and lines, arcs, circles and polylines that have a thickness, which stand up as walls. Each layer's color, or an entity's own, becomes a material, and layers that are off or frozen are left out. The drawing's unit is turned into meters and Z up into Y up, and a drawing far from its origin, as maps and sites are, is brought to it. Flat lines and text have nothing to show, and `3DSOLID` bodies, which are in a modeler's private form, are not read: export them as meshes. A SketchUp `.skp`, a Revit or an AutoCAD `.dwg` file comes in through one of these formats.

![A workshop in the Game view: the hall from a .dxf drawing, the bench and the robot arm from .dae files and the drill press from a .3ds file](../media/workshop.png)

The three readers were checked against files written by other programs: COLLADA and 3DS files from Assimp 6.0.4 beside the same models in glTF, and DXF files, text and binary, from ezdxf 1.4.3.

A `.step` or `.stp` file, as every CAD program writes, is read by `src/models/step`: solids, shells and surfaces with planes, cylinders, cones, spheres, rings, splines, and curves drawn along a line or turned about an axis, and shapes kept as triangles. Round faces are cut into triangles that stay within 1/2000 of the solid's size, and an edge is cut once for both of its faces, so no gap shows between them. Each part of an assembly is a node with its product's name, placed where the assembly puts it, and the file's colors become materials. Its unit is turned into meters and Z up into Y up. What the file marks as hidden stays out, unless it hides everything. Loose curves, notes, dimensions and pictures are not read.

![A flange from a STEP file in the Game view](../media/cad-file.png)

An `.ifc` file, as Revit, ArchiCAD and other programs for buildings write, is read by `src/models/ifc`: the project, its sites, buildings and floors are nodes, and every wall, slab, beam, door and window is a node under its floor with its name and the color of its surface or material, or of each triangle where the file says so. It reads shapes drawn along a line or turned about an axis from any outline, steel sections, pipes and rods, faceted solids, triangles and polygons, copies placed any number of times, and solids cut by planes and by each other; openings are cut out of their walls. Rooms, grids and notes are left out, as is what a file says about costs, times and properties. A building far from its origin is brought to it.

An `.iges` or `.igs` file, the older exchange format of CAD programs, is read by `src/models/iges`: solids, trimmed and bounded surfaces, and surfaces that stand alone, whether flat, round, turned, drawn or splines, each solid as a node of its own and all loose surfaces as one. A group placed in several spots is a node in each, colors become materials, and the unit in the file's header sets the size. Lines, notes and dimensions are left out.

An `.stl` file, binary or text, is read by `src/models/stl`: every solid is a node with its name, its faces are flat, and Z up becomes Y up. One unit is a meter; files for 3D printers are in millimeters, so set their Scale to 0.001 ([importing.md](importing.md)). The colors VisCAM and Magics keep with each triangle are used.

A `.ply` file, as text or binary in either byte order, is read by `src/models/ply`: points with their normals, texture places and colors, faces of any number of corners with places or colors of their own, and triangle strips. A file with no normals is smooth; Smooth edges in its settings changes that. The picture a `TextureFile` comment names is used, and without one the colors are. Axes and units stay as they are, since the format does not say what they mean. A file of points and no faces, or of splats, is a [scan](#splats-and-point-clouds).

An `.abc` file is Alembic, in which cloth, crowds and simulations are handed on with every frame worked out, and is read by `src/models/alembic`: objects with their moves, polygon and subdivision meshes with normals and texture places, and groups of faces, each of which becomes a material of its name for you to color, for one with the tints of an [outfit](animation.md#outfits). What moves becomes a clip named `Take` that starts at zero. A mesh whose points move plays through its frames as shapes, exactly at each frame and evenly in between, up to 256 of them; from a longer take, 256 spread evenly over it. A mesh whose faces change on the way stands still in its first frame. Hair, other curves and loose points become [tubes and small balls](#curves-and-loose-points) that move with the take; when points come and go, as in most sprays, they stand as in the first frame. NURBS patches become [smooth surfaces](#smooth-surfaces) and move with the take too. Both forms of the format are read: Ogawa, which programs write today, and the older HDF5 form, packed or not, which gives the same model. Cameras and lights are not read; Alembic keeps no colors or pictures.

![A quay in the Game view while the game plays: a red arm that bends with the bones of an FBX file, a flag that waves from an Alembic file, its cloth and stripe colored by an outfit, and a barrel, a crate and a coil of rope from a USD file](../media/moving-files.png)

A `.vdb` file is OpenVDB, the volumes that sculpting, scanning and simulation tools hand on, and is read by `src/models/volumes`. A level set, which holds how far each place is from a surface, becomes a model: each grid is a node with the name of the grid, closed wherever the level set is, with smooth normals and one point for each voxel the surface passes. Axes and sizes are taken as written, and turned, moved and mirrored grids are read. Numbers may be single, double or half precision, plain or packed with Blosc (LZ4, Zstandard or zlib inside) or zlib, in files of version 222 to 225, which OpenVDB has written since 3.0. Smoke, fire and other amounts have no surface, so they are left out and named in the list of imports; grids bent like the view of a camera are refused with that reason. Single and half precision files were compared with the models OpenVDB's own library makes of them; a double precision one only with the exact shape it describes, and Zstandard and zlib inside Blosc only with files Lathe's own tests write. A level set has as many triangles as its voxels ask for, so lower **Triangles to keep, %** in the import settings of a fine one.

The colors in the points of a glTF, FBX, COLLADA, OBJ, PLY, STL or USD file stay in the points of the model and blend across each triangle as they do in the program that made them. They multiply the material's color, and a material's code can read them ([materials.md](materials.md#colors-in-the-points-of-a-model)). An STL or PLY model in one color gets a plain material. A model colored in Blender 5.3 has the same colors here from glTF, FBX, OBJ, PLY and USD files, and an FBX file written by Lathe has them in Blender; colors in COLLADA and STL files were only tested with files Lathe's own tests write.

Double click a model in the Content view and `entity_create_model path=...` makes an entity named after the file, at the origin, as one step. The perspective cameras of a glTF, FBX, COLLADA or USD file and its lights (`KHR_lights_punctual` in glTF) become entities under it, named after their nodes, each a `camera_3d` or a `light_3d` standing and looking as in the file; clips do not move them. An FBX camera's film offset becomes the `shift` of its `camera_3d`, and an FBX camera or light with a target looks at it. A sun of pi watts a square meter is at strength 1, and a point or spot light of a given power lights what is around it as that power would, which sets its strength and how far it reaches, unless the file says it stops sooner. glTF gives lux and candela, at 683 lumens a watt, and numbers too small to be seen that way are taken as watts. FBX gives no unit: files Blender wrote are in watts, and in others 100 is full strength, falling off from one unit away when the light decays. COLLADA gives none either: files Blender wrote are in watts, and in others 1 is full strength. A model's scale and up settings ([importing.md](importing.md)) reach its cameras and lights too.

To hand a model to another tool, press **glTF**, **FBX** or **USD** under its name in its settings, or run `model_export path=art/robot.fbx to=out/robot.glb`. Any model Lathe reads is written the way its import settings make it: `.glb` in one file, `.gltf` with its `.bin` beside it, `.fbx`, or USD as `.usda`, `.usdc` or `.usdz`. A `.usdz` holds its pictures; the other two get a folder of them beside the file, named after it. A USD file has one timeline, which plays the first clip; what the other clips do with bones and shapes goes in beside it as animations of their own, which Lathe reads back, but nodes that are not bones move only in the first. `motion=` names a single clip to write instead. Nodes keep their names, places and parents, and parts, materials, tangents, skins, morph targets, clips, cameras and lights go along. FBX and USD files get the model's four-sided and larger faces when its import settings [keep them](importing.md), and triangles otherwise; glTF has only triangles. PNG and JPEG pictures go in as they are and others as PNG. `share=0.25` writes a simpler copy with a quarter of the triangles, taken out where they show least, over what the import settings leave; the answer says how many are left. Without `to` the file is a `.glb`, or what `as=` names (`gltf`, `fbx`, `usda`, `usdc` or `usdz`), and takes the model's name beside it, or the next free one, and a file that is there is written over only with `replace=true`.

The FBX file is binary version 7.4, in meters with Y up. FBX turns nodes by three angles, so turning and curved motion is written as 60 keys a second and other keys stay as they are. It has no place for a cutout, a shade picture or a picture of metal and roughness, and a picture's color can only be made lighter or darker, not tinted; glTF keeps all of these but is no use to a tool that reads only FBX.

`lathe ship` and the Ship view pack every model a scene names, a `.gltf`'s buffer files, an `.obj`'s `.mtl` files and the maps they name, and the pictures an `.fbx` names but does not embed or a `.dae`, `.3ds` or `.ply` names, and every file a USD file is made of, into the shipped folder at the same paths, so the game finds them there.

### Pictures that are joined

A model Lathe draws has one picture for roughness and metal, green and blue, and one for color and opacity. A file that keeps them apart, as FBX, OBJ and USD files do, has them joined while it is read, at the size of the larger one; a picture named for both roughness and metal is taken as already joined, green and blue. A picture of opacity makes a [cutout](materials.md) at half, white where the surface stays, whatever its middle values are: for glass or smoke, give the part a material whose `blend` is `see_through`. The files on disk are not changed.

### Splats and point clouds

A scan of a real place comes as Gaussian splats, soft colored ellipsoids that together look like a photograph from any side, or as a cloud of points from a laser scanner or a drone. A `splats_3d` draws either, where its entity stands, turned and scaled as it is. Double click the file in the Content view, drag it into the scene, or make a **Scan** in the Entity menu and pick its File.

![A courtyard in the Game view: a blossoming tree of Gaussian splats from an SPZ file, a stone arch of points from a LAS file and a bowl of points from an XYZ file beside a solid block](../media/scans.png)

| File | What is read |
| --- | --- |
| `.ply` | Gaussian splats as the training programs write them, and the packed form of them; points with or without colors, when the file has no faces |
| `.spz` | Splats in versions 1 to 4, with the axes the file names |
| `.sog` | Splats in versions 2 and 3, with their pictures inside |
| `.las` | Points of versions 1.0 to 1.4 in all forms, with color, or gray by brightness. Points marked as withheld are left out |
| `.laz` | The same points squeezed by LASzip, in chunks of a set or a varying size (Cloud Optimized Point Clouds too), as LASzip 2 and later write them. Files of LASzip 1, from before 2011, are refused; save those as LAS |
| `.xyz`, `.pts` | A point a line: x, y and z, then color from 0 to 1 or 0 to 255, parted by spaces, commas, semicolons or tabs |

| Field | |
| --- | --- |
| `file` | The scan |
| `color` | Multiplies its colors; the fourth number fades splats, points stay solid |
| `size` | Times the size of every splat or point, without moving them apart |
| `dot` | How wide one point is, in meters. 0 fits the gaps between the points of the file |
| `brightness` | Times how bright it is |
| `bands` | How finely the colors of splats change as you walk around them, 0 to 3; 0 is the fastest |

A scan holds the light it was taken in, so lamps do not change it, and it casts no shadow. Fog reaches it, solid things in front hide it, and it hides what is behind it. Splats are mixed from the back to the front in the colors as they are stored, which is how they were trained, and then laid over the scene. They are sorted again when the view turns; that and the reading of the file run beside the game, so a large scan appears a moment later and never stops a frame. See-through materials are drawn over splats, even those behind them.

Splats in PLY and SOG files have Y down and are turned over. LAS, XYZ and PTS have Z up, which becomes Y up, and their middle and ground are brought to the entity, since they are often given in map coordinates of millions of meters. A file of more than 16,777,216 splats or points is thinned to that many. The files are shipped as they are. All of these were tested with files Lathe's own tests write from the published descriptions of the formats.

### Curves and loose points

The curves of a USD or Alembic file, such as hair, grass, cables and ropes, are read by `src/models/strands` and become closed tubes as wide as the file says at each point. Loose points become balls of 20 triangles. Both are ordinary parts of the model from then on, with shadows, materials and import settings.

![A meadow in the Game view while the game plays: grass, stems and flower heads are the curves and loose points of one USD file in their own colors, and the reeds are curves that sway from an Alembic file](../media/curves.png)

| | |
| --- | --- |
| Kinds | straight, Bezier, B-spline, Catmull-Rom and NURBS with knots and weights; open, pinned to their ends or closed |
| Widths | one for all, one for each curve, or one for each point. Without any, curves are 1/500 and points 1/200 as wide as the whole object |
| Detail | 8 sides and 8 steps between points; 5 and 4 when all curves together would have more than 20,000 steps, 3 and 2 from 200,000 on. More than about two million steps or points are refused |

A strand of hair costs many triangles this way. For fur on a character that moves, `hair_3d` is made for it. Tubes have no texture places, and a curve's own normals, which would make it a flat band, are not used.

Curves of each kind and a cloud of points exported by Blender 5.3 lie where Blender draws them. Two things Blender leaves out of its Alembic files cannot be made up for: the knots of a NURBS curve, so one set to reach its end points stops short of them, and the colors.

### Smooth surfaces

The NURBS patches of a USD or Alembic file are cut into triangles that stay within 1/1000 of the patch's size of the true surface, finer where it bends and coarser where it is flat. Loops that trim a patch are followed: the outermost loop keeps what is inside it, a loop within it cuts a hole, and a loop within the hole leaves an island.

![A teal bowl with round windows, an orange sail and a cream dish with a hole and an island in it, all smooth patches of one USD file, in the Game view](../media/smooth-patches.png)

| | |
| --- | --- |
| Shape | any order up to 26 both ways, weights, and knots of any spacing |
| Loops | up to 1,024 in a patch, each of one or more curves with weights |
| Looks | normals of the true surface, texture places and `displayColor` given for all, for the four corners or for each point |

Normals stored in the file are not used. No other program's trimmed patches were at hand, so these were tested with shapes whose size is known and with files Lathe's own tests write.

### Playing clips

A glTF file's animations, and an FBX file's animation stacks, are read as clips, each with its name, its length and a channel per node and path (move, turn or size) with linear, stepped or cubic spline keys; turns blend along the sphere. Add an `animation_3d` beside a `model_3d` to play one:

| Field | Default | Meaning |
| --- | --- | --- |
| `clip` | empty | the clip's name; empty plays the file's first clip |
| `time` | 0 | seconds into the clip, moved on by the built-in tick system |
| `speed` | 1 | how many clip seconds pass per second of play; negative plays backward |
| `start` | 0 | seconds added to `time`, to set entities playing the same clip apart |
| `loop` | on | wraps at the clip's length; off holds the first or last key past either end |
| `playing` | on | off keeps `time` where it is |

The system `lathe_animate` runs on each fixed tick and adds the tick's step times `speed` to `time` for every playing entity, so a clip runs the same at any frame rate and a script can read, set or pause it like any other field. When drawing, each node is posed from the clip and the model's parts follow their nodes, children carrying along with their parents; the pose is the change from the node's rest place, so a part's own placement in the file stays as it was. A clip name the file does not have leaves the model at rest.

### Skinned models

A glTF mesh on a node with a `skin` bends with that skin's joints. Each vertex names up to four joints and their weights (`JOINTS_0` and `WEIGHTS_0`, in bytes or shorts; with a second set as well, the four strongest of the eight are kept), and the skin gives each joint its inverse bind matrix. As glTF has it, the skinned node's own place is set aside: its joints alone put it in the world. Joints are ordinary nodes, so the clips above move them like any other node. FBX skins are read into the same joints and weights.

Skinned meshes are bent on the graphics card. Each joint's matrix is its posed place times its inverse bind matrix; a frame writes the matrices of each model and pose once into a buffer, and the vertex shader blends each vertex's joints by their weights, normals and tangents with it, in the main pass and in the sun and lamp shadow passes alike. Entities showing the same model in the same pose share one set of matrices each frame. A vertex naming a joint its skin does not have, or a skin naming a node that does not exist, is refused when the file is read. Morph targets and the details of skinning are in [animation.md](animation.md#3d-animation).

The solids are built in `src/graphics/solids` and drawn by `src/graphics/meshes` into a color and depth target the canvas keeps for the view, on Vulkan and on the processor reference alike.