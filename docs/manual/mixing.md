# Mixing 2D and 3D

Every Lathe scene is a 3D space, and 2D content lives in it on planes ([play.md](play.md)). This page covers the features that cross between the two: playing a 3D scene as a 2D game, 2D art standing in a 3D scene as lit paper, sprites with depth in every pixel, holding 3D bodies to a plane, 2D bodies that leave their plane for 3D and come back, and 3D models turned into 2D sprite sheets.

## Flatten

![The scene view with the camera selected: a ground, a pillar, three ledges at different depths and a drum, with the flattened collision drawn in amber in the plane of the hero](../media/flatten.png)

A `flatten_3d` plays a 3D scene as a 2D platformer seen along the camera. The scene's solids are projected along the view into 2D collision shapes, depth ignored, so a ledge far behind lines up with a ledge in front exactly as it looks, and 2D bodies run and jump through the result. Turn the view a quarter and the shapes are made again from the new side: a gap that was closed by something behind may open, and a ledge that was out of reach may line up.

Put it on the camera. On any other entity it drives the scene's main camera, the `camera_3d` with the smallest stable id. With several, the one with the smallest stable id is used.

| Field | Default | Meaning |
| --- | --- | --- |
| `turn` | 0 | The view's angle about the up axis, in degrees, from 0 to 360. At 0 the camera looks down -Z, with +X to its right |
| `step` | 90 | How far one turn goes, in degrees: 90 for quarter turns, or any angle |
| `layers` | every layer | A mask of the `collider_3d` layers that count; bit n for layer n, 4294967295 for all |
| `meshes` | on | Whether a `mesh_3d` with no collider counts as a solid of its shape, on layer 0 |
| `height` | 10 | How many meters of the world the camera shows top to bottom, drawn straight on with no perspective; 0 keeps the camera's own lens |
| `ease` | 0.3 | Seconds the camera takes to swing round when the view turns |
| `follow` | none | An entity the camera keeps in the middle of the view |
| `distance` | 50 | How far back from what it follows the camera stands, in meters |
| `request` | 0 | Turns asked for: add 1 to turn by one step, -1 to turn the other way |
| `turning` | 0 | Seconds left before the next turn may be taken, counted down by the engine |
| `from` | 0 | The angle the current swing started from |
| `right`, `toward` | +X, +Z | The view's axes: across the screen, and from the scene toward the camera. Written by the engine every tick |
| `contacts` | empty | The engine's contacts kept from tick to tick |

### Collision from the scene

On every tick the engine system `lathe_flatten` projects, along the view:

- every `collider_3d` on a layer in `layers`, and
- with `meshes` on, every `mesh_3d` entity with no collider and no model, as a box, ball, thin board, cylinder or cone of its shape; a card does not count.

A box, cylinder or cone becomes the outline of its corners on the screen; a ball becomes a circle; a capsule becomes a 2D capsule, or a circle when it is seen end on. Entities with a `rigid_body_2d` or `collider_2d` never count, so a hero's own mesh is not ground. A sensor gives a 2D sensor. A solid with a dynamic or kinematic `rigid_body_3d` becomes a moving shape that carries its velocity across the screen, so a lift moved by 3D physics carries a 2D hero standing on it.

Outlines that are upright boxes on screen, do not move and are not sensors are merged: where they touch or overlap, with the same layer, friction and bounce, they are joined and cut again into as few boxes as a sweep from the top down finds. A floor built of a row of blocks is one box, a gap between two ledges that a block behind fills is closed, and a body slides along the top without catching on the seams. Edges less than half a millimeter apart count as touching. Slopes, solids turned toward the view, circles and capsules stay as they are.

### Bodies in the view

A `rigid_body_2d` or `collider_2d` on an entity placed by a 3D `position`, with no `position_2d`, lives in the flattened view while a `flatten_3d` is in the world; `lathe_physics` leaves it to `lathe_flatten`. Its 2D place is its position along `right` across and up the screen, and its `velocity` is in those terms: `velocity.x` runs along the screen whichever way the view faces. It collides with the projected shapes and with the other bodies in the view on the same solver as every other 2D body ([physics.md](physics.md)), with the gravity, substeps and layer masks of `physics_settings`, and its hits come to game code as `collision_2d` events naming the 3D entity it touched; a merged shape is named after the first entity whose solid lies in it. Its rotation is the view's turn about the up axis followed by its own 2D angle, so a card or a mesh on it faces the camera.

While a `flatten_3d` is in the world, `cast_2d` casts into the flattened view, in the same terms.

### Depth

A body's depth, its place along `toward`, never changes its collisions. The engine sets it by one rule:

1. Each tick a body stands on a solid, its depth becomes that solid's: the depth of the middle of the solid whose top, straight under the body's middle, is within 5 cm of the body's bottom. Where several are, the one with the highest top is used, then the one nearest the camera, then the one with the smallest entity id.
2. On the tick the view turns, every body's depth is set the same way from the solids below it in the new view, however far below. A body with nothing below it keeps its depth.

Only the depth moves, straight along the new view, so no body moves on the screen when the view turns. Because a body that landed on a ledge far behind stands at that ledge's depth, it still stands on the ledge after a turn, wherever the ledge now appears. Static 2D colliders are never moved.

### Turning

Add to `request` from game code, or use `flatten_turn`. On the next tick with no swing under way, `turn` moves by `step` times the request and the request is cleared; quarter turns use exact axes, so blocks on a grid stay exactly on it. On that tick the collision is made from the new view, the kept contacts are forgotten and the depths are set as above. The camera then swings to the new angle over `ease` seconds along a smooth curve while the bodies in the view hold still, keeping their velocities, and play goes on when it lands. A request made during a swing waits for it to end. `turning` set in a scene file holds the first request back that many seconds, as `<samples>/room/flatten.scene` does.

### The camera

The driven camera faces the view: its rotation is the turn about the up axis. With `follow` set it stands `distance` meters back along `toward` from the followed entity, at its height. With `height` above 0 the camera draws straight on, `height` meters top to bottom and as wide as the window, so solids at every depth line up on the screen as they line up for collisions; its `near` and `far` still clip, measured from the camera, so choose `distance` to keep the whole level between them.

![A hero lands on a ledge, the view swings a quarter turn about it, and it still stands on the ledge, now seen from its end](../media/clip-flatten.png)

### In game code

```cpp
struct hero {

	float speed = 4.0f;
	float jump = 7.0f;

};

[[lathe::system ( tick )]]
void steer ( lathe::query < lathe::rigid_body_2d&, const hero& > heroes, lathe::query < lathe::flatten_3d& > views, const lathe::input& keys );

void game::steer ( lathe::query < lathe::rigid_body_2d&, const hero& > heroes, lathe::query < lathe::flatten_3d& > views, const lathe::input& keys ) {

	for ( auto [ body, who ] : heroes ) {

		body.velocity.x = keys.move.x * who.speed;

		if ( ( keys.pressed & 1u ) && lathe::abs ( body.velocity.y ) < 0.01f )
			body.velocity.y = who.jump;

	}

	for ( auto [ view ] : views ) {

		if ( keys.pressed & 2u )
			view.request -= 1;

		if ( keys.pressed & 4u )
			view.request += 1;

	}

}
```

### In the editor

Select the entity with the `flatten_3d` and the scene view draws the flattened collision in amber, in the plane through the entity it follows (or 50 meters in front of a camera that follows nothing), next to the green outlines of colliders. Entity, 2D tools, Turn flattened view (`flatten_turn by=1 id=@...`) turns the view by one step, or by `by` steps, -1 for the other way: in the editor it changes `turn` and the camera's rotation and place as one step that undo takes back; while playing it adds to `request`, so the game turns on its next tick. `id` may be left out to use the selected entity, or the scene's first `flatten_3d`. The inspector shows the step, the layers mask and the other fields like any component's.

`<samples>/room/flatten.scene` is the scene in the pictures. The picture above is `lathe --editor --scene <samples>/room/flatten.scene --select Camera --view scene --shot docs/media/flatten.png --size 1920x1080 --reference`, and the clip is `lathe --editor --scene <samples>/room/flatten.scene --view game --record docs/media/clip-flatten.png --record-ticks 150 --record-every 3 --size 1600x900`.

### Cost

The shapes are made again on every tick from the components, like all physics, so a solid added, moved or removed by game code counts on the next tick. A level of 500 blocks at scattered depths with 10 bodies in the view takes about 1.2 ms a tick on one core of a Ryzen 7 5800X in a release build, turns included (`flatten_large_level_steps_within_budget` holds the median tick under 8 ms).

## Flats

![The Game view of a paper diorama: a brick house wall with raised bricks and paper edges, hills, a tree, a fence and a pond made of 2D art, standing among a cube and a ball, lit by the sun and casting shadows](../media/flats.png)

A `flat_3d` puts an entity's 2D art, its `sprite_2d` or its `tile_map_2d`, into the 3D scene where the entity stands: the art lies in the entity's own x and y, facing its +Z, turned and sized with it. It is lit by the same sun, lamps and sky as the solids, casts shadows in the shape of its pictures and takes shadows from everything else, and the depth buffer sorts it with solids, so a cube in front hides it and it hides a cube behind it. Both sides show. The 2D canvas no longer draws art that has a `flat_3d`.

| Field | Default | Meaning |
| --- | --- | --- |
| `thickness` | 0 | How thick the art is, in meters. 0 draws thin cards; above 0 the art becomes paper or card stock with edges you can see |
| `layers` | 8 | How many slices make the thickness or the relief, from 2 to 32 |
| `relief` | empty | A height map: a grayscale picture laid out like the art (the same sheet of cells for a tile map). With it, the art rises toward its front by up to `thickness` where the map is bright |
| `cutout` | 0.5 | Parts of the pictures less opaque than this are cut away, in the view and in shadows |
| `shadows` | on | Whether it casts shadows |

A tile map becomes one card per painted tile, cut from its sheet by the tile's number and flipped and turned as the tile is in 2D; a sprite becomes one card of its `frame`, `size`, `pivot` and flips, so a `flipbook` animates it as it does in 2D. A card's cut of a sheet is named `<picture>#flat=<cell>,<columns>,<rows>,<slice>,<slices>[,<height map>]` and is cut once and kept like any picture.

With `thickness`, the art is drawn as `layers` slices spread from half the thickness behind its plane to half in front, the inner ones a shade darker, so the edges of a cut-out shape follow its outline exactly and read as paper; a tile map also gets four edge cards per tile, so a wall of tiles seen from the side is solid. With a `relief` map, slice k of n keeps only the parts of the picture whose height is above k / n, so bright parts stand forward of dark ones: bricks above their mortar, a window set into its frame. Slices are cards, so at grazing angles thick art shows its layers; keep `thickness` to a few centimeters or raise `layers`.

Entity, 2D tools, Make a flat (`flat_make id=@... thickness=0.02`) gives a sprite or tile map a `flat_3d` as one step.

The tests `flats_draw_in_depth_order_lit_and_shadowed` and `flats_thickness_shows_edge_on` draw flats on the reference renderer and check its pixels: a cube in front hides a flat, a flat hides a cube behind it, a flat casts its shadow on the ground and takes a cube's shadow, and a thick flat seen edge on shows its edge where a thin one is a line.

The picture above is `<samples>/paper/project/flats.scene`, whose art is drawn by a script; it is `lathe --editor --scene project/flats.scene --view game --shot docs/media/flats.png --size 1920x1080`, run in `<samples>/paper` so the scene finds its `art` folder.

The art's `smooth` is kept: off, its pixels stay hard squares however close the camera comes. A `sprite_2d`'s `normals` light the flat too, from the front and from behind, flipped with the art.

## Depth sprites

![The Game view of three pixel-art robots on a floor: a red rail runs behind the first, in front of one side of the second and behind its other side, and behind the third, and each robot casts the shadow of its own shape](../media/depth-sprites.png)

A `depth_3d` gives each pixel of 2D art in a 3D scene its own place in depth, from a depth picture laid out like the art. Things in the scene then pass behind the near parts of a sprite and in front of its far parts, one pixel at a time, and the sprite casts the shadow of its shape instead of a card's. It goes beside a `sprite_3d`, or beside a `flat_3d` with a `sprite_2d` or a `tile_map_2d`; sheets of cells are cut like the art's.

| Field | Default | Meaning |
| --- | --- | --- |
| `picture` | empty | The depth picture, black nearest and white farthest; the red channel counts. Empty, or a picture that cannot be read, leaves a plain card |
| `near`, `far` | 0, 1 | How far behind the card's plane black and white lie, in meters, times the entity's z scale. Below 0 is in front of the card |
| `thickness` | 0.5 | How far back from its surface the art is solid, in meters |

A pixel stays where the card draws it on the screen: its point moves along the line of sight until it is as deep behind the card's plane as the picture says, and it is hidden, lit and shaded there. The art therefore looks as it was drawn, best from near the angle it was drawn at, and the scene around it fits. Seen from behind, each pixel lies on the back of its solid, `thickness` behind the front. With `smooth` off, light and shadow fall on whole pixels of the art, so lit pixel art stays pixel art.

For shadows, the space between `near` and `far` is searched along each ray of light for the first point inside the art's solid, so a sprite's shadow has its depth, and it changes as the light moves. Parts under the `cutout` cast nothing. With a `depth_3d`, a flat's own `thickness`, `layers` and `relief` are not used.

Entity, 2D tools, Give art depth (`depth_make id=@... path=art/hero_depth.png near=-0.25 far=0.75 thickness=0.1`) does it as one step. A [turned sheet](#turned-sprites) already has a depth picture and knows its range: `turned_use` on an entity with a `flat_3d` sets the `depth_3d` as well.

The test `depth_sorts_each_pixel_of_a_card` stands cubes among the near and far halves of one card, in perspective and straight on, and `depth_casts_the_shadow_of_its_shape` compares the shadows of a thin and a thick shape under an overhead sun.

The robots are one model, `<samples>/turned/art/robot.glb`, turned into a sheet from three angles and shown by three `flat_3d` entities; the picture is `lathe --editor --project project/turned.lathe --view game --play-ticks 25 --shot docs/media/depth-sprites.png --size 1920x1080`, run in `<samples>/turned`.

## Pixel meshes

![The Game view of the same robot four times on a floor: smooth, then as pixel art, held to an eight-color palette, and with a dark outline, with a red rail passing behind and in front of its parts](../media/pixel-meshes.png)

A `pixel_3d` beside a `mesh_3d` or `model_3d` draws it live as pixel art. The mesh stays a mesh: it turns, plays its clips, takes the scene's lights and shadows, casts its own smooth shadow, and hides and is hidden by the rest of the scene one pixel at a time.

| Field | Default | Meaning |
| --- | --- | --- |
| `palette` | empty | A picture whose opaque pixels are the colors every pixel is held to, up to 256, chosen as [turned sprites](#the-sheet) choose them. Empty, or a picture that cannot be read, keeps the lit colors |
| `pixels` | 16 | Pixels a meter. At 0 the mesh is drawn plain |
| `outline` | clear | A color drawn one pixel round the mesh; with an alpha of 0 there is none |

For clips that move in steps as hand-drawn pixel art does, put a [`stepped_3d`](animation.md#stepped-animation) beside it.

A palette is applied last, after exposure, tone and grading, so the colors on screen are exactly those of the picture whatever the camera does. Glow, vignette and local exposure change within a pixel of art, so a mesh with a palette takes none of them. Glass or a glowing particle in front of the mesh still changes what is seen, but only to other colors of the same palette. The camera's smoothing, temporal anti-aliasing and sharpening ([play.md](play.md#post-effects)) leave pixel meshes alone, so their pixels keep hard edges. The pixels lie on a grid fixed in the world and turned with the view, so a mesh that moves across the view goes over by whole pixels and its shading does not crawl while it does. Pixels that are the same size in meters keep the same size on screen in a flattened or straight-on view; in perspective, near ones are larger. For pixel art that lands on whole screen pixels, give the view a height at which a pixel of art is a whole number of screen pixels.

Each view keeps up to 64 palettes and one sheet of 2048 by 2048 pixels for all the pixel meshes in sight. A mesh that would be larger than the sheet, or finds it full, is drawn plain, so keep `pixels` to what the art needs: a 2 m figure at 16 pixels a meter takes about 32 by 36.

The picture is `lathe --editor --project project/turned.project --scene project/pixels.scene --view game --play-ticks 25 --shot docs/media/pixel-meshes.png --size 1920x1080 --reference`, run in `<samples>/turned`.

The test `pixeling_draws_whole_palette_pixels` finds a lit ball drawn in whole blocks of its palette's colors and no others, `pixeling_moves_by_whole_pixels` moves a cone by less than half a pixel and by one, and `pixeling_sorts_each_pixel_among_meshes` pushes cubes through a ball's front and side, in perspective and straight on. `pixeling_palettes_hold_behind_glass_and_glow` puts glass, a glow and a plain ball in front of two balls with palettes of their own, and `pixeling_lamp_at_the_edge_lights_as_on_a_mesh` compares a ball lit from past the view's edge with the same ball drawn plain.

## Plane physics

![The scene view during play: a blue crate thrown out of the flattened view flies back to a wall, bounces and returns to its plane, while an orange ball held to a turned plane rolls along it](../media/clip-handover.png)

Two components let bodies move between 2D and 3D on the one solver.

### Holding a 3D body to a plane

A `plane_3d` on an entity with a `rigid_body_3d` keeps it on a plane: it moves only across the plane, never along its normal, and with `spin` on it turns only about that normal, like a 2D body; with `spin` off it never turns.

| Field | Default | Meaning |
| --- | --- | --- |
| `across` | +X | The plane's first axis |
| `up` | +Y | The plane's second axis; the normal is `across` crossed with `up` |
| `spin` | on | Whether the body may turn about the normal |

The plane runs through wherever the body is, at any angle, so a body pushed partly out of it by a slope or another body stays at its depth, and collisions, pushes and gravity act only across it. The solver takes the motion along the normal out of every change it makes to the body (impulses, gravity, contacts), and the body's place along the normal is kept exactly from tick to tick. The test `plane_holds_a_body_on_a_turned_plane` pushes a ball partly out of a plane turned 30 degrees and finds it at the same depth to a billionth of a meter two seconds later.

Entity, 2D tools, Hold to a plane (`plane_hold id=@... facing=z`) gives the body a `plane_3d` facing a world axis (`x`, `y` or `z`), or the flattened view (`view`), as one step.

### 2D bodies that leave their plane

A `handover_2d` on a 2D body lets it leave its plane as a 3D body and come back. Its plane is the 2D world's z = 0, or, in a flattened view, the view's plane at the body's depth.

| Field | Default | Meaning |
| --- | --- | --- |
| `leave` | 0 | A speed out of the plane, in meters a second. Set it to send the body out on the next tick; above 0 is toward the camera, or +z |
| `reach` | 0.1 | How near the plane counts as back on it |
| `back` | on | Whether it comes back when it returns to the plane |
| `free` | off | Whether it is a 3D body now; written by the engine |
| `away`, `flattened`, `side`, `normal`, `depth` | | Where its plane is and where it is from it; written by the engine |

On the tick it leaves, the engine system `lathe_handover`, which runs before `lathe_physics`, gives it a `rigid_body_3d` with the 2D body's kind, mass, damping and gravity scale, moving with the same speed across and up the plane plus `leave` along the normal and spinning at the same rate about the normal, and a `collider_3d` of its shape if it has none: a box as deep as it is wide, a ball for a circle, a capsule for a capsule. A body in the z = 0 world swaps its `position_2d` and `rotation_2d` for a `position` and `rotation`; a body in a flattened view keeps its place. From then on it is a 3D body among the others, and the 2D worlds leave it alone.

Once it has been farther than `reach` from its plane, it comes back as soon as it crosses the plane or is within `reach` of it: it is set on the plane, its speed across and up the plane and its spin about the normal become its 2D speed and spin, and anything along the normal is dropped. Its turn in the plane comes from where its up side points. The test `plane_handover_keeps_speed_and_spin_out_and_back` checks both handovers bit for bit.

While playing, Play, Leave the plane (`handover_leave id=@... speed=4`) sends a body out, as game code does by setting `leave`.

```cpp
[[lathe::system ( tick )]]
void knock ( lathe::query < lathe::handover_2d&, const crate& > crates, const lathe::input& keys );

void game::knock ( lathe::query < lathe::handover_2d&, const crate& > crates, const lathe::input& keys ) {

	for ( auto [ handing, which ] : crates )
		if ( ( keys.pressed & 8u ) && !handing.free )
			handing.leave = -6.0f;

}
```

`<samples>/room/plane.scene` is the scene in the clip, recorded with `lathe --editor --scene <samples>/room/plane.scene --view scene --record docs/media/clip-handover.png --record-ticks 210 --record-every 3 --size 1600x900`. The crate comes back at the ground's depth, not the depth it left at: once it is back in the flattened view it stands on the ground, and the [depth rule](#depth) puts it there.

## Turned sprites

![The Turned Sprites view with a robot's sheet open: its model, clip, three angles and other settings, the sheet's three rows listed, and the frames of its walk drawn as pixel art below](../media/turned-sprites.png)

A turned sheet draws a 3D model and its clips into 2D sprite sheets: a picture of colors, a picture of normals for 2D lights and a picture of depth, at a pixel size, frame rate and palette you choose, from as many view angles as you like. The sheet is a `.turned` file in the game's folder that keeps the settings and stays linked to its model; the pictures are written beside it and named after it, so `art/hero.turned` gives `art/hero.png`, `art/hero_normal.png` and `art/hero_depth.png`.

| Setting | Default | Meaning |
| --- | --- | --- |
| `model` | | A `.gltf`, `.glb`, `.fbx`, `.obj`, `.dae`, `.3ds`, `.dxf`, `.step`, `.stp`, `.ifc`, `.iges`, `.igs`, `.stl`, `.ply`, `.abc`, `.vdb`, `.usd`, `.usda`, `.usdc` or `.usdz` file in the game's folder |
| `clips` | every clip | The model's clips to turn, by name, in this order. A model with no clips is turned at rest |
| `angles` | 0 | View angles about the up axis, in degrees: 0 looks at the model's front (its +Z side), 90 at its +X side |
| `pitch` | 0 | How far the view looks down at the model, in degrees, from -89 to 89 |
| `rate` | 12 | Frames a second taken from each clip |
| `cell` | 32 | The width and height of one frame, in pixels, from 4 to 512 |
| `light` | lit | `lit`: lit by a sun from the upper left, in front of the model, over a soft ambient. `flat`: the materials' own colors and glow, unlit, for sprites that 2D lights light through their normals |
| `palette` | none | Colors every pixel is held to: a picture whose opaque pixels are the colors, or a list such as `#1a1c2c #5d275d #b13e53`; up to 256 |
| `outline` | none | A color such as `#000000` drawn one pixel round the model in each frame |

### The sheet

The sheet has one row per clip and angle, the clips in order and each clip's angles in order, and one column per frame. A clip L seconds long gives L times `rate` frames, rounded up, frame k taken k / `rate` seconds in, so a looping clip does not repeat its first frame at the end; a sheet is as wide as its longest clip, and shorter rows end in empty cells. A sheet is at most 8192 pixels a side.

The view is straight on, with no perspective, and every frame from every angle shares one scale and one place: the model's origin lands on the same pixel in every cell, in the middle across and on a whole pixel down, so the sprite's pivot never moves from frame to frame or angle to angle. The scale is the largest at which the whole model, in every frame of every clip from every angle, fits in a cell with a pixel to spare on each side. The `.turned` file keeps what the turn found: the cells across and down, the pixels a meter, the pivot as a sprite's `pivot` takes it, the depth range and each row's clip, angle and frame count.

Each frame is drawn by the same renderer as the 3D scene, with no smoothing, so every pixel is the model or clear and pixel art keeps hard edges.

- **Color.** The lit or flat colors. With a `palette`, each pixel becomes the nearest palette color, by distance in red, green and blue weighted 3, 4 and 2, a tie going to the earlier color; a palette picture gives its opaque colors in reading order, each once. The `outline` is the pixels next to the model, above, below or beside it in the same cell, and is held to the palette as well.
- **Normals.** The way each pixel faces, as the view sees it: red from left (0) to right (255), green from down (0) to up (255), blue from flat on the screen to facing out of it, the layout `sprite_2d.normals` takes ([play.md](play.md#normals)). Clear pixels are clear; outline pixels face straight out.
- **Depth.** Gray from 0 at the nearest point of the whole sheet to 255 at the farthest, along the view. The `.turned` file keeps the range in meters from the model's origin, positive away from the viewer, so a pixel of gray g lies near + g / 255 × (far - near) meters behind the origin.

### Using a sheet

A `sprite_2d` with the color picture as `picture`, the normals as `normals`, the sheet's cells as `columns` and `rows`, a `size` of `cell` divided by the pixels a meter (so it is as big as the model) and the sheet's `pivot`, and a `flipbook` with `first` at the row times `columns`, `count` the row's frames and `rate` the sheet's, plays one clip from one angle. Entity, 2D tools, Use turned sprites (`turned_use id=@... path=art/hero.turned row=0`) sets all of it as one step, and the [depth](#depth-sprites) too when the entity has a `flat_3d`. Game code changes the row to change clip or angle by setting `first` and `count`.

### Staying linked

The `.turned` file keeps a hash of the model file and the files it reads beside it (a `.gltf`'s buffers and textures), of the palette picture, and of its own settings, as they were at the last turn. When any of them changes, or one of the pictures is missing, the sheet is out of date: the Turned Sprites view says so and why, and `turned_check` reports it. `turned_update path=art/hero.turned` turns a sheet again; with no path it turns every sheet in the game that is out of date, and only those. Saving a model does not turn its sheets by itself, since a turn takes a moment; turn them when you are ready.

### The Turned Sprites view

Window, Turned Sprites (`view_show view=turned`) opens a tab with a field for each setting, Browse buttons for the sheet, the model and the palette picture, and Turn, Turn again and Use on selected. Name a new sheet's file to start one, or an existing one to load its settings. Below, the view says whether the sheet is up to date, lists its rows, and shows its color, normals or depth at a whole-number zoom with the chosen row marked; Use on selected plays that row. With On the processor checked, turns are drawn on the processor's reference renderer, which gives the same bits on every machine; otherwise on the graphics card. The picture above is `lathe --editor --project project/turned.lathe --act "turned_open path=art/robot.turned" --shot docs/media/turned-sprites.png --size 1920x1080 --reference`, run in `<samples>/turned`.

| Action | Does |
| --- | --- |
| `turned_make path=... model=... clips=... angles=... pitch=... rate=... cell=... light=... palette=... outline=... processor=...` | Writes the `.turned` file with these settings and turns it |
| `turned_update path=... processor=...` | Turns a sheet again; with no path, every sheet that is out of date |
| `turned_check path=...` | Says whether a sheet, or every sheet, is up to date, and what changed |
| `turned_use id=@... path=... row=...` | Shows a sheet's row on an entity, as above |

The test `turned_cube_gives_fixed_pixels_on_the_reference` turns a cube made by the test at 16 pixels from two angles on the reference renderer and fixes the hashes of its three pictures; `turned_palette_is_honored_exactly` checks that every pixel of a bent arm's frames is a palette color or clear; `turned_changes_mark_the_sheet_stale` changes the model, a clip and a picture and finds the sheet out of date each time.