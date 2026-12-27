# The SDK

Game code includes one header, `sdk/lathe/lathe.h`. It holds no system or standard headers, so a module builds fast and keeps the same-bits promise.

`lathe.h` only includes the files beside it, one for each topic. Each of them also works on its own. The [reference](reference.md) lists every type, field and call in them with what it does.

`lathe reference --out docs/manual/reference.md` writes that page from the headers and from `sdk/lathe/words.lines`, which holds the descriptions, and names whatever has none.

| Files | Hold |
| --- | --- |
| `basics.h`, `vectors.h`, `rotations.h`, `math.h` | Number types, limits, `entity`, vectors, quaternions and math functions |
| `placement.h`, `building.h`, `graphics.h`, `cameras.h`, `sound.h`, `physics.h`, `animation.h`, `navigation.h`, `bags.h`, `powers.h`, `quests.h`, `talks.h`, `assets.h` | The components a scene is made of |
| `input.h`, `network.h`, `saves.h`, `devices.h`, `ui.h`, `report.h`, `sketch.h` | The plain data that passes between a game and the engine |
| `world.h` | Queries, commands and events |
| `drawing.h`, `sketching.h`, `controls.h`, `sounds.h`, `rays.h`, `ways.h`, `attacks.h`, `chance.h`, `interface.h` | What systems ask for to draw, read input, play sounds, cast rays, roll numbers and lay out screens |
| `desk.h`, `panes.h`, `aims.h` | What actions, builders, windows and scene tools of your own work with in the editor |
| `keeping.h`, `loading.h`, `storage.h`, `awards.h`, `online.h`, `links.h`, `logging.h` | Tags and kept values, assets, saved games, matches, web requests and the console |
| `registry.h`, `importing.h`, `engine.h` | How a module and the engine find each other |

## New code

Right-click a folder in the Content view and pick **New code**, choose a kind and type a name. The files open in the Code view, build as they are and are the project's to change. `code_new kind=behavior name=guard` does the same as an action, and `lathe new behavior guard games/Kite` from a terminal, where the game's folder can be left out when the terminal is in it.

![Picking the kind of a new piece of code in the Content view](../media/new-code.png)

| Kind | Makes |
| --- | --- |
| `component` | `guard/guard.h` with values an entity holds. They show in the Inspector |
| `behavior` | A component and a system that runs every entity that has it, in `guard.h` and `guard.cpp` |
| `system` | A function that runs every tick over the entities it asks for |
| `resource` | Values the whole game has once, such as a score |
| `event` | Something that happened, sent by one system and read by others in the next phase that runs |
| `module` | A folder with a namespace of its own: components in `parts/parts.h`, systems in `rules/rules.h` and `rules/rules.cpp` |
| `match` | The rules of a match with rounds, sides, scores and coming back; see [below](#the-rules-of-a-match) |

Each goes in a folder of its own name in the game's code folder, or in the folder that was clicked. Names have small letters, digits and `_`. Nothing is written over, and words that mean something in C++ are refused.

## The rules of a match

`lathe new match duel`, or **Match** in the New code bar, makes a module that keeps a match between any number of sides. It is ordinary game code: change it, or take out what the game does not need. In the scene it wants:

| Component | On | Holds |
| --- | --- | --- |
| `duel::board` | One entity | `round_time`, `between_time`, `back_time` and `rounds_to_win`, and as it goes the `phase`, `round`, `time_left` and `winner` |
| `duel::side` | An entity for each side | Its `number`, and its `points` in this round and `wins` in the match |
| `duel::contender` | Every player | The `side` they play for, `knockouts`, `losses` and whether they are `alive` |
| `duel::start_place` | An entity with a position for each place | The `side` that starts there |

A match goes from `WARMUP` to `PLAYING` and `BETWEEN_ROUNDS`, and to `FINISHED` once a side has won `rounds_to_win` rounds. When a round begins everyone is alive and moved to a start place of their side.

The game says who went down, from a system on the tick:

```cpp
void game::arrows_hit ( lathe::query < const arrow& > arrows, lathe::emit < duel::knocked_out > tell ) {

	for ( auto [ arrow ] : arrows )
		if ( arrow.struck.valid ( ) )
			tell ( { arrow.struck, arrow.owner } );

}
```

With `back_time` at 0 the fallen wait for the next round, and the last side standing wins. With a time in seconds they come back after it, and the side with the most points when the round's time is up wins. Equal points win nobody the round.

Movement and weapons ask `contender.alive` before they act. Online, the rules run on the server, and `board`, `side` and `contender` are sent to every player when their entities have a [`net_entity`](networking.md). Start places are read from `position`, so a 2D game changes `duel_place` to `position_2d`.

## What it holds

| Part | Is |
| --- | --- |
| `int8_t` to `uint64_t`, `size_t` | The same typedefs the engine uses |
| `lathe::entity` | An id: index and generation |
| `vector2`, `vector3`, `vector4`, `quaternion`, `vector2d`, `vector3d` | Math values laid out like the engine's |
| `gradient` | Up to eight color keys: `keys` used, `at` (eight places from 0 to 1) and `colors` (eight `vector4`); a field of it gets the gradient editor in the inspector ([play.md](play.md#particles)), and `gradient_color ( field, at )` reads its color at a place |
| `position`, `rotation`, `scale`, `position_2d`, `rotation_2d`, `scale_2d` | The built-in transform components |
| `shape_2d`, `camera_2d` | A shape the engine draws for its entity (`kind` `SHAPE_2D_BOX` or `SHAPE_2D_CIRCLE`, `color`), and the 2D camera (`height` in units, `background`, `pixels` for pixel art, `coarse` to draw at its resolution, `view`, the part of the window it fills); see [play.md](play.md#shapes-and-cameras) |
| `follow_2d`, `room_2d` | A 2D camera that follows (`target`, `offset`, `box`, `ahead`, `settle`, `leap`, and the engine's `passed`, `drift`, `seen`, `rooms`, `shares`, `held`), and a part of the level that holds its view (`size`, `ease`); see [play.md](play.md#following-and-rooms) |
| `gather_2d`, `gathered_2d` | A 2D camera that keeps a group in view (`group`, `edge`, `least`, `most`, `settle`, and the engine's `span`, `before`, `held`), and an entity that belongs to one (`group`, `size`); see [play.md](play.md#groups) |
| `camera_rig`, `hands_3d` | A 3D camera that circles, trails, watches or rides along a rail after its `target` and keeps out of walls, and a model drawn as a player's own hands; see [play.md](play.md#camera-rigs) |
| `parallax_2d` | Lets an entity and all under it pass the camera slower or faster than the scene (`share`, `from`); see [play.md](play.md#backdrops) |
| `kick` | How a camera moves when it is jolted, drawn as curves (`across`, `up`, `forward`, `tilt`, `swing`, `roll`, `reach`, `turn`, `lasts`, `strength`, and the engine's `age`, `moved`, `turned`); see [play.md](play.md#several-cameras) |
| `shot`, `shake`, `jolt` | Which of several cameras shows and how it takes over (`rank`, `ease`, and the engine's `live`, `share`, `passed`), how a camera shakes (`reach`, `turn`, `speed`, `fade`, `amount`), and the event that shakes it (`at`, `strength`, `radius`); see [play.md](play.md#several-cameras) |
| `parting` | Two cameras that share the screen while two players are near and split it when they part (`other`, `first`, `second`, `near`, `far`, `settle`, `stacked`, and the engine's `line`, `held`); see [play.md](play.md#a-line-that-comes-and-goes) |
| `mesh_3d`, `camera_3d`, `light_3d` | A solid the engine draws in 3D (`shape` `MESH_3D_CUBE`, `SPHERE`, `PLANE`, `CYLINDER`, `CONE`, `CAPSULE`, `TORUS` or `CARD`, `color`), the 3D camera (`field_y` in degrees, `near`, `far`, `background`, `height`, `shift`, `view`) and lights (`kind` `LIGHT_3D_SUN`, `LIGHT_3D_POINT` or `LIGHT_3D_SPOT`, `color`, `intensity`, `range`, `cone`, `inner`, `shadows`); see [play.md](play.md#solids-and-3d-cameras) |
| `sprite_2d` | A picture in a 2D scene, or one cell of a sprite sheet: `picture`, `color`, `size`, `pivot`, `frame`, `columns`, `rows`, `flip_x`, `flip_y`, `smooth`, `normals`; see [play.md](play.md#shapes-and-cameras) |
| `flipbook` | Steps a `sprite_2d` through cells of its sheet on the tick: `first`, `count`, `rate`, `time`, `loop`, `playing`; see [play.md](play.md#shapes-and-cameras) |
| `light_2d` | A light for 2D scenes: `kind` (`LIGHT_2D_POINT`, `LIGHT_2D_GLOBAL`, `LIGHT_2D_SPOT`, `LIGHT_2D_AREA`, `LIGHT_2D_SUN`), `color`, `intensity`, `radius`, `shadows`, `height`, `soft`, `cone`, `inner`, `size`, `picture`, `code`, `own`; see [play.md](play.md#lights-in-2d) |
| `material_2d` | The material a 2D entity is drawn with: `file`, a `.material` file in the game's folder, and `own`, four numbers for its code; see [materials.md](materials.md#materials-in-2d) |
| `stencil_2d`, `cut_2d` | An entity whose drawing cuts others (`edge`, `shown`), and one drawn only inside or outside it, with all under it (`by`, `outside`, `trims`); see [play.md](play.md#stencils) |
| `grains_2d`, `pour_2d` | A field of falling grains (`kinds`, a `.grains` file, `width`, `height`, `pixels`, `rate`, and the engine's `start`, `cells` and `waited`), and the event that pours a kind into one or digs it out (`into`, `at`, `radius`, `kind`, `over`); see [grains.md](grains.md) |
| `glow_2d`, `flood_2d` | Beside a shape, sprite, tile map or grains, light of its own (`color`, `intensity`) and how much light it passes on (`bounce`); and light spreading over the whole 2D view, one a scene (`strength`, `sky`, `depth`, `pixels`, `bounces`); see [play.md](play.md#flood-light) |
| `shadow_2d` | What casts an entity's shadow in 2D light: `from` (`SHADOW_2D_SPRITE`, `SHADOW_2D_COLLIDER`, `SHADOW_2D_NONE`) and how closely a sprite's outline is followed (`tolerance`); see [play.md](play.md#shadows-of-sprites) |
| `tile_map_2d` | A grid of tiles from one sheet: `picture`, `cells` (a `buffer < uint16_t >`), `color`, `cell`, `columns`, `rows`, `width`, `height`, `smooth`, `solid`, `layer`, `rules`, `art`, `grid` (`GRID_2D_SQUARE`, `GRID_2D_DIAMOND`, `GRID_2D_HEX_ROWS`, `GRID_2D_HEX_COLUMNS`); see [play.md](play.md#tile-maps). Read it with `lathe::tiles` and change it with a `lathe::lay_2d` event ([play.md](play.md#tiles-in-game-code)) |
| `tile_object_2d` | On a copy that a tile placed: the `map` it came from, its cell (`x`, `y`) and its `tile`. The engine adds it; see [play.md](play.md#tiles-that-place-patterns) |
| `object_2d` | What a Tiled or LDtk object brings along: `kind`, `properties`, `points` (a `buffer < vector2 >`), `size`, `shape` (`OBJECT_2D_RECTANGLE`, `ELLIPSE`, `POINT`, `POLYGON`, `POLYLINE`, `TILE`, `TEXT`); see [importing.md](importing.md#what-the-scene-gets) |
| `bone_2d`, `skin_2d`, `ik_2d` | A 2D bone (`length`, `rest_position`, `rest_angle`, `rest_scale`), a sprite skinned to bones (`bones`, `weights`, `binds`, `columns`, `rows`, `mesh`) and a bone reaching for a target (`target`, `kind` `IK_2D_TWO_BONE` or `IK_2D_CCD`, `chain`, `iterations`, `weight`, `order`, `flip`); see [animation.md](animation.md) |
| `morph_2d` | Named shapes of a sprite's own points and their weights (`shapes`, `names`, `amount`, `keys`, `values`; `set ( "Smile", 0.8f )`, `get` and `clear`); see [animation.md](animation.md#sprite-shapes) |
| `clip_2d`, `animator_2d`, `animation_event_2d` | A clip of keys (`tracks`, `names`, `length`, `rate`, `loop`), the animator playing and fading clips (`clip`, `next`, `time`, `speed`, `next_time`, `fade`, `faded`, `playing`) and the event it sends (`who`, `clip`, `key`, `time`); `event_key ( "step" )` is an event name's key; see [animation.md](animation.md#animators) |
| `particles_3d` | An emitter of camera-facing particles: `picture`, `start`, `end`, `size_start`, `size_end`, `rate`, `life`, `speed`, `spread`, `gravity`, `blend` (`PARTICLES_3D_ALPHA`, `PARTICLES_3D_ADD`), `most`, `playing`, `color_over_life` (a `gradient`); see [play.md](play.md#particles) |
| `curve` | Up to eight keys of a smooth curve that never passes them: `keys` used, `at` (eight places from 0 to 1) and `level` (eight numbers); a field of it gets the graph editor in the inspector ([editor.md](editor.md#editing-curves)), and `curve_level ( field, at )` reads its height at a place, as in `damage * lathe::curve_level ( gun.falloff, distance / gun.reach )` |
| `sound_3d` | A sound placed in the world: `clip`, `volume`, `pitch`, `near`, `far`, `loop`, `playing`, `bus` (a bus of the game's mixer file, the master when empty), `falloff` (`SOUND_INVERSE`, `SOUND_LINEAR`, `SOUND_SQUARE`, `SOUND_CURVE`), `levels` (a `curve`), `cone_inner`, `cone_outer`, `cone_level`, `doppler`, `priority`, `speed`, `walls`, `air`, `paths`, `echoes`; see [play.md](play.md#sound-in-3d) and [sound.md](sound.md) |
| `sprite_3d` | A picture as a card in a 3D scene: `picture`, `color`, `size`, `pivot`, `facing` (`SPRITE_3D_FLAT`, `SPRITE_3D_CAMERA`, `SPRITE_3D_UPRIGHT`), `cutout`, `shadows`, `smooth`; see [play.md](play.md#sprites-in-3d) |
| `atmosphere_3d` | Beside a `sky_3d`, makes it the sky of real air, lit by the sun light: `blue`, `haze`, `ozone`, `height`, `tint`; see [play.md](play.md#atmosphere) |
| `line_3d` | A round line or cable through points: `color`, `radius`, `sag`, `repeat`, `metal`, `rough`, `sides`, `closed`, `smooth`, `shadows`, `points`; see [play.md](play.md#lines-and-cables) |
| `trail_3d` | A ribbon along the way an entity moves: `color`, `end_color`, `width`, `end_width`, `seconds`, `step`, `bright`, `on`, `add`, `picture`; see [play.md](play.md#trails) |
| `shaped_3d` | Triangles filled by a system: `points`, `normals`, `across`, `corners`, with `color`, `metal`, `rough`, `shadows`, `smooth`; see [play.md](play.md#meshes-from-code) |
| `day_3d` | On a sun `light_3d`, moves it by a date, an hour and a place, with the moon and stars at night: `year`, `month`, `day`, `hour`, `zone`, `latitude`, `longitude`, `north`, `pace`, `moonlight`, `moon_size`, `stars`; see [play.md](play.md#day-and-night) |
| `sky_3d` | The sky behind and above a 3D scene: `top`, `horizon`, `ground`, `intensity`, `sun_size`, `light`, `turn`, `picture`; see [play.md](play.md#sky) |
| `post_3d` | Post effects on a 3D camera: `exposure`, `tone` (`POST_3D_NONE`, `POST_3D_NEUTRAL`, `POST_3D_FILMIC`, `POST_3D_TRUE_HUE`), `bloom`, `bloom_threshold`, `vignette`, `saturation`, `contrast`, `anti_aliasing` (`POST_3D_ALIASED`, `POST_3D_SAMPLES_2`, `POST_3D_SAMPLES_4`, `POST_3D_SAMPLES_8`, `POST_3D_SUPERSAMPLE`, `POST_3D_TEMPORAL`), `smoothing`, `sharpness`, `bloom_spread`, `bloom_color`, `dirt_strength`, `dirt`, `see_through` (`POST_3D_SORTED`, `POST_3D_MIXED`), `bloom_shape_size`, `bloom_shape`; see [play.md](play.md#post-effects) |
| `filter_3d` | A `.shade` file that changes the picture of a camera, of all of them or of those in a zone: `file`, `picture`, `own`, `share`, `order`, `stage` (`FILTER_3D_PICTURE`, `FILTER_3D_LIGHT`); see [play.md](play.md#your-own-filters) |
| `pass_3d` | A drawing pass of the game, a `.shade` file that reads and writes pictures by name: `file`, `picture`, `first`, `second`, `third`, `writes`, `own`, `size`, `order`, `stage` (`PASS_3D_PICTURE`, `PASS_3D_LIGHT`, `PASS_3D_SOLID`, `PASS_3D_SHOWN`), `keep`; see [play.md](play.md#your-own-passes) |
| `camera_picture` | Draws what the camera on its entity sees into a picture for materials instead of on the screen: `name`, `width`, `height`; see [play.md](play.md#a-camera-in-a-picture) |
| `live_picture` | A picture a compute shader of the game makes over from step to step, for materials: `name`, `file`, `own`, `width`, `height`, `rate`; see [materials.md](materials.md#live-pictures) |
| `live_buffer` | Rows of numbers a compute shader of the game makes over from step to step, for the code of materials: `name`, `file`, `own`, `rows`, `rate`, `given`; see [materials.md](materials.md#live-buffers) |
| `flare_3d` | Lens flares of the light beside it, or on a camera of everything bright: `strength`, `size`, `color`, `ghosts`, `spread`, `halo`, `streak`, `turn`, `fringe`, `near`, `threshold`; see [play.md](play.md#lens-flares) |
| `order_3d` | Which see-through thing is drawn over which: `order`, higher over lower; see [play.md](play.md#particles) |
| `mark_3d` | A `number` by which a camera's filter finds a mesh, model or sprite, even a hidden one; see [play.md](play.md#your-own-filters) |
| `values_3d` | Up to four numbers or colors of the entity's material, changed by name for it alone; see [materials.md](materials.md#values-of-one-entity) |
| `exposure_3d` | Exposure of a 3D camera: `automatic`, `least`, `most`, `low_share`, `high_share`, `brighten`, `darken`, `shadows`, `highlights`, `dim`, `bright`, `span`; see [play.md](play.md#exposure) |
| `grading_3d` | Color grading of a 3D camera: `temperature`, `tint`, `red`, `green`, `blue`, `lift`, `gamma`, `gain`, `dark`, `bright`, `balance`, `table`, `table_share`; see [play.md](play.md#color-grading) |
| `hues_3d` | What becomes of each color of a 3D camera's picture: `red`, `yellow`, `green`, `cyan`, `blue`, `magenta`, each a turn, a strength and a brightness; see [play.md](play.md#color-by-color) |
| `crease_3d` | How a 3D camera darkens corners and creases in the light of the sky, and lets lit things throw light on what is near: `strength`, `reach`, `bounce`, `rays_reach`; see [play.md](play.md#creases-and-contacts) |
| `mirror_3d` | What smooth surfaces mirror for a 3D camera: `strength`, `reach`, `thick`, `rough`, and `rays`, `rays_reach`, `rays_rough`; see [play.md](play.md#reflections-of-the-scene) |
| `spill_3d` | The light that lit things and the open sky throw on surfaces, for a 3D camera: `strength`, `rays`, `reach`; see [play.md](play.md#bounced-light) |
| `focus_3d` | What a 3D camera is focused on: `target`, `distance`, `blur`, `most`, `blades`; see [play.md](play.md#focus) |
| `motion_3d` | How a 3D camera blurs what moves: `blur`, `camera`, `most`, `steps`; see [play.md](play.md#motion-blur) |
| `detail_3d` | How far off a far model may be drawn for a 3D camera, and whether what walls hide is left out: `error`, `fade`, `hide`; see [play.md](play.md#detail-of-far-models) |
| `zone_3d` | A part of the world that changes how 3D cameras inside it look: `shape`, `size`, `soft`, `share`, `order`; see [play.md](play.md#zones) |
| `quality_3d` | How much every 3D camera spends: `level`, and with `own` the rest; see [play.md](play.md#quality-levels) |
| `quality_for` | Which computers the `quality_3d` beside it is for: `card`, `system`, `name`, `memory_least` and `memory_most`; see [play.md](play.md#levels-for-each-computer) |
| `resolution_3d` | How large a 3D camera's picture is drawn: `scale`, `least`, `rate`, `sharp`; see [play.md](play.md#resolution) |
| `lens_3d` | The lens of a 3D camera: `bend`, `wide`, `fringe`; see [play.md](play.md#lens) |
| `shared_value` | A number or color materials follow by its `name`: `value`; see [materials.md](materials.md#values-shared-by-the-whole-scene) |
| `wind_3d` | The wind that moves materials with `sway` or `flutter`, blowing where its entity faces: `strength`, `gusts`, `pace`, or around it with a `reach`, `outward`; see [materials.md](materials.md#wind) |
| `decal_3d` | A picture or material laid over the surfaces inside a box: `picture`, `color`, `size`, `metal`, `rough`, `turn`, `soft`, `order`; see [play.md](play.md#decals) |
| `splats_3d` | A scan drawn as Gaussian splats or as points: `file`, `color`, `size`, `dot`, `brightness`, `bands`; see [play.md](play.md#splats-and-point-clouds) |
| `fog_3d` | Fog over a 3D scene: `color`, `density`, `halves`, `start`, `most`, `sun`, `focus`, `haze`, `haze_spread`; see [play.md](play.md#fog) |
| `cloud_3d` | Clouds in the sky: `color`, `cover`, `uneven`, `density`, `ragged`, `height`, `thick`, `size`, `reach`, `wind`, `shadow`, `steps`, `over`, `mirrored`; see [play.md](play.md#clouds) |
| `water_3d` | Open water with waves: `color`, `clear`, `size`, `height`, `length`, `direction`, `spread`, `steep`, `ripples`, `foam`, `shore`, `speed`, `seed`; `water_height` tells how high it stands; see [play.md](play.md#open-water) |
| `beam_3d` | Lights that show in the fog: `sun`, `lamps`, `forward`, `reach`, `steps`; see [play.md](play.md#light-in-fog) |
| `light_layers` | Names for the sixteen light layers: `layer_1` to `layer_16`; see [play.md](play.md#lamps) |
| `mist_3d` | Fog in one place: `shape`, `size`, `color`, `density`, `soft`, `uneven`, `puffs`, `drift`; see [play.md](play.md#light-in-fog) |
| `surround_3d` | A room that lights and is mirrored by what is inside it: `size`, `soft`, `strength`, `light`, `bounces`, `live`, `picture`; see [play.md](play.md#rooms-that-light-and-mirror) |
| `flat_mirror_3d` | A flat mirror, a polished floor or still water that shows the scene before it: `size`, `strength`, `away`, `thick`; see [play.md](play.md#flat-mirrors) |
| `bake_3d` | Light worked out once in the editor and kept in a file: `file`, `texels`, `samples`, `bounces`, `widest`, `pages`, `strength`; see [play.md](play.md#baked-light) |
| `baked_3d` | Marks a thing that never moves and holds baked light, or a lamp whose own light is baked: `finer`, `slot`; see [play.md](play.md#baked-light) |
| `liquid_3d` | A liquid held by a closed mesh or model: `fill`, `sway`, `pace`, `damping`, `top`; see [materials.md](materials.md#liquids) |
| `finish_3d` | The paint, wear and stickers of one item: `paint`, `wear`, `seed`, `detail`, `sticker_1` to `sticker_4` and their places; see [materials.md](materials.md#finishes) |
| `material_3d` | The material a mesh or model wears: `file`, a `.material` file in the game's folder, and `own`, four numbers for its code; see [materials.md](materials.md) |
| `materials_3d` | Materials for single surfaces of a model (`name_1`, `file_1` to `name_8`, `file_8`), by the names they have in its file; see [materials.md](materials.md#several-materials-on-one-model) |
| `model_3d`, `animation_3d` | A glTF model drawn from the game's folder (`path`) and the clip it plays (`clip`, `time`, `speed`, `start`, `loop`, `playing`); see [play.md](play.md#playing-clips) |
| `skeleton_3d`, `animator_3d`, `animation_event_3d` | A 3D model's pose kept in the scene (`pose`, `joints`, `weights`, `moved`), the animator that poses it on the tick from clips or a state machine (`machine`, `clip`, `next`, `time`, `speed`, `next_time`, `fade`, `faded`, `loop`, `playing`, `root_motion`, `keys`, `values`, `state`; `set ( "speed", 2.0f )`, `get` and `fire ( "jump" )` reach parameters by name), and the event it sends (`who`, `clip`, `key`, `time`); see [animation.md](animation.md#3d-animators) |
| `gesture_3d` | Plays a move of the character's state machine once over its states (`play ( "Reload" )`, `then`, `stop`, `is_playing`, `speed`, `weight`); see [animation.md](animation.md#gestures) |
| `arrive_3d` | Where a gesture's `arrive` stretch brings the character (`target`, `place`, `gap`, `turn`); see [animation.md](animation.md#arriving-at-a-target) |
| `stepped_3d` | Draws a 3D model in held poses, on twos or threes (`rate`, `start`, `held`), all of it or some `materials`; see [animation.md](animation.md#stepped-animation) |
| `morph_3d` | Morph targets of a 3D model set by name over its clips (`amount`, `keys`, `values`; `set ( "Smile", 0.8f )`, `get` and `clear`); see [animation.md](animation.md#morph-targets) |
| `ik_3d`, `feet_3d` | A goal under a character that bends its pose toward a target (`kind` `IK_3D_TWO_BONE`, `IK_3D_AIM`, `IK_3D_LOOK`, `IK_3D_BODY` or `IK_3D_HOLD`, `joint`, `target`, `offset`, `pole`, `axis`, `weight`, `chain`, `weights`, `limit`, `order`), and feet stood on the ground by ray casts (`left`, `right`, `height`, `above`, `reach`, `layers`, `weight`, `pole`, `hips`); see [animation.md](animation.md#reaching-aiming-and-looking-in-3d) |
| `rig_3d` | A rig graph on a character and its controls set by name (`rig`, `weight`, `keys`, `values`; `set ( "crouch", 0.5f )`, `get` and `clear`); see [animation.md](animation.md#rig-graphs) |
| `wear_3d` | What a character with an outfit wears, by name (`keys`, `values`; `wear ( "Hat", "Cap" )`, `shape ( "Belly", 0.4f )` and `tint ( "Skin", 0xc08a5e )`); see [animation.md](animation.md#outfits) |
| `stances_3d` | Named poses of joints and morph targets on a character, each shown from 0 to 1 (`stances`, `weight`, `keys`, `values`; `set ( "Wince", 0.5f )`, `get` and `clear`); see [animation.md](animation.md#stances) |
| `rove_3d` | Plays the place in a list of clips that best fits how a character stands and where it is asked to go (`rove`, `wanted`, `waited`, `cost`); see [animation.md](animation.md#roving) |
| `legs_3d` | Legs of a character that walk without clips (`feet`, `groups`, `stride`, `lift`, `time`, `above`, `reach`, `layers`, `ride`, `tilt`, `settle`, `weight`, `pole`, `state`); see [animation.md](animation.md#walking-without-clips) |
| `pace_3d`, `pace_budget` | Lets a character be posed less often the farther it is from a camera (`near`, `far`, `slowest`, and as it goes `every`, `since`, `span`, `passed`, `shown`), and the most `joints` to pose in a tick, a resource; see [animation.md](animation.md#crowds-and-budgets) |
| `tie_3d` | On an entity under a character, a joint tied to another joint or an entity (`kind` `TIE_3D_FOLLOW`, `TIE_3D_POINT` or `TIE_3D_TWIST`, `order`, `joint`, `source`, `target`, `offset`, `turned`, `across`, `turn`, `axis`, `up`, `weight`, `keep`); see [animation.md](animation.md#tying-joints) |
| `sway_3d` | On an entity under a character, a joint that lags and swings with everything below it (`joint`, `pull`, `damping`, `air`, `gravity`, `limit`, `weight`, `order`, `clear`, `state`); see [animation.md](animation.md#swaying-hair-tails-and-cloth-strips) |
| `ragdoll_3d`, `hit_3d` | Physics taking a character's pose (`active`, `ragdolled`, `recover`, `faded`, `mass`, `layer`, `react`, `stiffness`, `damping`, `description`, `state`, `back`, `reaction`), and the event that hits a character (`who`, `point`, `impulse`); see [animation.md](animation.md#ragdolls-and-hit-reactions) |
| `rigid_body_3d`, `collider_3d`, `rigid_body_2d`, `collider_2d` | Bodies the engine moves on each tick, and their shapes (`BODY_DYNAMIC`, `BODY_KINEMATIC`, `BODY_STATIC`; `COLLIDER_BOX`, `SPHERE`, `CAPSULE`, `CYLINDER`, `CONE`; `COLLIDER_2D_BOX`, `CIRCLE`, `CAPSULE`); see [physics.md](physics.md) |
| `random`, `random_stream`, `random_settings` | Random numbers that come out the same in every run, replay and predicted tick: `start` gives a stream, and `next`, `below`, `range`, `unit`, `between`, `chance` and `in_circle` draw from it; see [simulation.md](simulation.md#random-numbers) |
| `ways`, `way_ask`, `way_found` | Questions about navigation meshes from a system: nearest ground, how far to walk, the corners of a way, whether one can walk straight, and lists of them at once; see [navigation.md](navigation.md#questions-from-game-code) |
| `rays`, `hit`, `passage`, `probe` | Questions to the 2D or 3D physics world from a system: rays, sweeps, overlaps, nearest points, lines through walls and batches of them; a `hit` holds `what`, `point`, `normal`, `distance` and `surface`; see [physics.md](physics.md#rays-in-game-code) |
| `flatten_3d` | Plays a 3D scene as 2D along the view: `turn`, `step`, `layers`, `meshes`, `height`, `ease`, `follow`, `distance`, `request` (add 1 or -1 to turn), and the engine's `turning`, `from`, `right`, `toward` and `contacts`; see [mixing.md](mixing.md#flatten) |
| `flat_3d` | Draws a sprite's or tile map's art in the 3D scene, lit and shadowed: `thickness`, `layers`, `relief` (a height map picture), `cutout`, `shadows`; see [mixing.md](mixing.md#flats) |
| `depth_3d` | Gives each pixel of a sprite or flat its own depth in the 3D scene: `picture` (black nearest, white farthest), `near`, `far` and `thickness` in meters; see [mixing.md](mixing.md#depth-sprites) |
| `pixel_3d` | Draws a mesh or model in the 3D scene as pixel art: `palette` (a picture of the colors to hold to), `pixels` a meter and `outline`; see [mixing.md](mixing.md#pixel-meshes) |
| `plane_3d`, `handover_2d` | A 3D body held to a plane (`across`, `up`, `spin`), and a 2D body that can leave its plane and come back (`leave`, `reach`, `back`, and the engine's `free`, `away`, `flattened`, `side`, `normal`, `depth`); see [mixing.md](mixing.md#plane-physics) |
| `nav_mesh_3d`, `nav_agent_3d`, `nav_flyer_3d`, `nav_area_3d`, `nav_costs_3d`, `nav_link_3d`, `nav_leaps_3d` | An agent that flies (`nav_flyer_3d`); a navigation mesh the engine bakes from the scene (`agent_radius`, `agent_height`, `climb`, `slope`, `cell_size`, `tile_cells`, `from`, `layers`, and `baked`, a `buffer < uint8_t >`), an agent it walks there (`target`, `going`, `speed`, `acceleration`, `stopping`, `lift`, `state` `NAV_AGENT_IDLE`, `MOVING`, `ARRIVED` or `BLOCKED`, and `path`, a `buffer < vector3 >`), the areas and links that change its routes, and what each kind of ground costs one agent (`nav_costs_3d`), and jumps, drops and climbs found while baking (`nav_leaps_3d`); see [navigation.md](navigation.md) |
| `bag`, `pickup`, `stats`, `effects`, `abilities`, `quests`, `facts`, `talk` | What a character carries, its health and mana, what is on it, what it can do, its quests and its conversations; see [parts.md](parts.md) |
| `senses`, `noticed`, `nav_spot` | Sees and hears what carries `noticed` and remembers it (`sight`, `angle`, `hearing`, `memory`, `who`, `place`, `how`), and a place that one character at a time can take (`kind`, `rest`, `holder`, `take`, `leave`); a `noise_made` event is heard. See [minds.md](minds.md#senses) |
| `mind` | Decides what an entity does by the steps of a `.mind` file (`file`, `thinking`, `every`, `goal`, `about`), and hands the acts it picks to game code with `doing`, `began`, `seconds`, `done`, `failed`, `set` and `get`; see [minds.md](minds.md) |
| `interface_page` | Shows a `.page` file of the interface with the values of an entity, without code (`file`, `about`, `order`, `on`); see [interface.md](interface.md#pages) |
| `interface_panel` | Puts that page on a flat or bent surface in the 3D world that can be clicked (`size`, `across`, `down`, `curve`, `reach`, `clicks`, `lit`); see [interface.md](interface.md#pages-on-surfaces-in-the-world) |
| `deeds` | Runs the rules of a `.deeds` file without code (`file`, `running`), with `get` and `set` for its values; see [deeds.md](deeds.md) |
| `collision_3d`, `collision_2d`, `physics_settings` | The events sent when colliders start and stop touching (`COLLISION_BEGIN`, `COLLISION_END`), and the resource holding gravity, substeps and the layer masks |
| `still` | Says that an entity never moves; baked `light`, navigation `paths` and drawing go by it, and the log warns when it moves; see [editor.md](editor.md#still-and-moving-entities) |
| `scene_region` | A box in the level whose `scene` opens when a visitor comes near and closes when all have left: `size`, `ahead`, `slack`, `pace`; see [below](#scenes-that-open-by-distance) |
| `scene_visitor` | The tag of an entity that opens scene regions by where it is; without any, the cameras do |
| `scene_note` | A note that the editor's scene view shows, `words` and `color`; it is not in the shipped game; see [editor.md](editor.md#notes-on-the-scene) |
| `scene_physics` | Gravity of one scene: `gravity`, `gravity_2d`, `substeps`; see [physics.md](physics.md#settings-and-layers) |
| `tick`, `input`, `input_event`, `stretch`, `stretches` | The built-in resources: the step in seconds, the tick number and the ticks a second the project runs at ([simulation.md](simulation.md)), and the sampled input with every change at its fraction of the tick; `stretches` walks a tick from one change to the next ([simulation.md](simulation.md#sub-tick-input)) |
| `local_inputs` | A resource with the `input` of every player on this computer, and `joined ( player )` ([input.md](input.md#players-on-one-computer)) |
| `input_past`, `input_mark` | A component that remembers a player's last presses and directions: `note ( input, step, mirrored )` each tick, then `entered ( motion, action, within, pace, charge )` for a motion with a button and `pressed ( action, within )` for an early press ([input.md](input.md#motions-and-early-presses)) |
| `net_entity`, `net_input`, `network`, `net_peer`, `net_flow`, `net_sight`, `net_wall`, `net_lent`, `net_ahead` | Networking: the component that makes an entity replicated (`id`, `owner`, `priority`, `distance`), a player's input laid out like `input`, the resource saying where the world runs (`slot`, `role` `NETWORK_OFFLINE`, `NETWORK_SERVER` or `NETWORK_CLIENT`, `server_tick`, `rtt`, `delay`, `clients`, `corrections`, `joining`, `watching`, `ended`), the events sent when a client joins or leaves (`slot`, `joined`) and when one is lost or comes back (`net_away`: `slot`, `away`), the event about a player whose presses no hand makes (`net_odd`: `slot`, `kind`, `action`, `milliseconds`, `spread`), an event's direction, what keeps a player from being sent to those who cannot see it, and which player's computer moves an entity (`net_lent`: `slot`, `speed`); `rays.cast_3d_seen_by ( shooter, ... )` is a ray cast against the world as that player saw it; see [networking.md](networking.md) |
| `view` | The built-in frame resource: the window's width and height, the blend between the last two ticks, and the time. Frame state, so tick systems cannot read it |
| `cursor` | The built-in frame resource that shows the pointer or holds the mouse for looking around ([input.md](input.md#looking-around)) |
| `draw` | Painting, for draw systems: `shape`, `rectangle` (with an optional corner radius), `frame`, `circle`, `glow`, `line`, `text` (returns the width it took), `push` and `pop` of a 2D affine transform |
| `ui`, `ui_item`, `ui_result`, `ui_kind`, `ui_property`, `ui_align`, `ui_anchor`, `ui_verb`, `ui_argument` | The game's interface, for frame and draw systems: `panel`, `row`, `column`, `grid`, `columns`, `scroller`, `end`, `space`, `label`, `button`, `check`, `slider`, `field`, `picture`, `progress`, then `size`, `grow`, `align`, `gap`, `padding`, `anchor`, `anchor_at`, `stretch`, `bleed` and `style ( class )` on the item just added, `enabled ( on )` for the items after it, `screen`, `push`, `pop`, `top`, `depth` and `back` for a stack of screens, `say ( key, ... )`, `plural ( key, count, ... )` and `language ( code )` for text from the game's string tables, and `press ( action )` to press an action for the next tick; see [interface.md](interface.md) |
| `controls`, `control`, `pad_look`, `pad_finger`, `pad_shake`, `pad_trigger`, `pad_force`, `phone_place`, `phone_heading` | This player's own controls, for frame systems: `context_on`, `read`, `key`, `mouse`, `pad`, `shake`, `light`, `trigger`, `force`, `place` and `heading`; see [input.md](input.md#controls-in-the-games-code) |
| `sounds` | `play ( name, volume, pitch )`: plays `sounds/<name>.wav` from the game's folder once, centered, or the file itself when the name has an extension (`"music/theme.ogg"`) or is an `asset`; see [play.md](play.md#sound-in-3d). Sound is output only and never feeds back into tick state |
| `listener_3d` | Hears the world's sounds from its entity in place of the 3D camera: `volume`, `active`; several split the screen; see [play.md](play.md#sound-in-3d) |
| `surface_3d` | What a collider is made of: `kind` (`SURFACE_STONE`, `SURFACE_BRICK`, `SURFACE_WOOD`, `SURFACE_PLASTER`, `SURFACE_GLASS`, `SURFACE_METAL`, `SURFACE_EARTH`, `SURFACE_WATER`, `SURFACE_CLOTH`), `density`; it sets how much a wall muffles, see [play.md](play.md#air-and-walls) |
| `air_3d` | The scene's air: `temperature`, `humidity`, `pressure`, `loss`; see [play.md](play.md#air-and-walls) |
| `ambience_3d` | The background of a place: `shape` (`AMBIENCE_BOX`, `AMBIENCE_BALL`, `AMBIENCE_EVERYWHERE`), `size`, `edge`, `fade`, `volume`, `priority`, `active`; see [play.md](play.md#ambience) |
| `ambience_layer_3d` | One sound of it, on the same entity or a child: `clip`, `bus`, `kind` (`AMBIENCE_BED`, `AMBIENCE_SHOT`, `AMBIENCE_FIELD`), `volume`, `every_least`, `every_most`, `near`, `far`, `pitch_swing` |
| `echoes_3d` | Turns the scene's echoes on: `mode` (`ECHOES_BAKED`, `ECHOES_LIVE`), `level`, `bus`; see [play.md](play.md#rooms-that-echo) |
| `echo_point_3d` | How one place echoes, filled by baking: `low`, `middle`, `high`, `span`, `level`, `baked` |
| `sounds.play_on ( bus, name, volume, pitch, speed )` | Plays a sound like `play`, on a bus of the game's mixer file, faster or slower at the same pitch by `speed`; an unknown bus plays on the master; see [sound.md](sound.md#game-code) |
| `sounds.play_at ( place, name, volume, pitch, bus, near, far, walls )` | Plays a sound once at a place in the world |
| `sounds.play_when ( frame, name, volume, pitch, bus )`, `sounds.look ( )` | Plays a sound on an exact frame of the sound clock, and reads that clock with the beat and bar of the score that plays, as `sound_facts`; see [sound.md](sound.md#exact-timing) |
| `sounds.score ( file, part )`, `score_end ( seconds )`, `part ( name, start )`, `layer ( name, decibels, seconds, start )`, `hit ( name )` | Music in parts and layers that changes on the beat; see [sound.md](sound.md#scores) |
| `sounds.choose ( name, value )` | Chooses which sounds of a set play, such as the ground for footsteps; see [sound.md](sound.md#sound-sets) |
| `sounds.bus_gain ( bus, decibels, seconds )`, `sounds.bus_mute ( bus, mute )` | Sets a bus's gain in decibels, gliding there over `seconds` (0 is at once), or mutes it; the file's own value comes back only when the file changes that bus |
| `sounds.effect ( bus, effect, setting, value, seconds )`, `sounds.effect_enable ( bus, effect, enabled, seconds )` | Sets one setting of a bus's effect, or fades the effect in or out; see [sound.md](sound.md#effects) for the effects and their settings |
| `sounds.music ( file, seconds, bus, volume )`, `sounds.music_end ( seconds )` | Plays a file over and over as music, read as it plays, crossfading from the last over `seconds`, or fades it out; see [sound.md](sound.md#music) |
| `sounds.mood ( name, seconds )` | Moves the mix into a mood of the mixer file, or back out with no name; see [sound.md](sound.md#moods) |
| `sounds.listen ( bus )` | Reads a bus's level, loudness, bands and sudden starts, as `bus_facts`; see [sound.md](sound.md#listening-to-a-bus) |
| `film` | Plays a film for whatever shows its picture: `file`, `screen`, `bus`, `time`, `length`, `speed`, `volume`, `playing`, `loop`, `ended`; see [film.md](film.md) |
| `sounds.microphone_open ( device, seconds )` and the other `microphone_` calls | Open a microphone, read its level and samples, hear it on a bus, play it back or save it; see [sound.md](sound.md#microphone) |
| `microphone_request`, `microphone_act`, `microphone_facts` | What those calls send through `engine::microphone_ask`, and what comes back |
| `online`, `online_request`, `online_act` | For frame systems: `host ( port, only_here, password, level )`, `fetch ( )`, `join ( address, password )`, `watch ( address, password )`, `share ( )`, `code ( )`, `list ( name, details )`, `browse ( shown )`, `listings ( games )`, `seek ( wish )`, `seek_end ( )`, `steady ( milliseconds )`, `talk ( on )`, `mute ( slot, on )`, `speaking ( slot )`, `meter ( shown )` and `leave ( )`; what they send to the engine through `engine::online_ask`, `engine::online_code`, `engine::online_listings` and `engine::online_speaking`; see [networking.md](networking.md#hosting-and-joining-from-the-game) |
| `web`, `web_request`, `web_answer`, `web_act`, `web_state` | For any system but a drawing one: `get ( address )`, `ask ( request )`, `look ( number )`, `say ( number, words )`, `send ( number, bytes, size )`, `hear ( number, message )` and `end ( number )`; what they send to the engine through `engine::web_ask`; see [networking.md](networking.md#asking-a-web-server) |
| `seats`, `seat_request`, `seat_act` | For any system but a drawing one: `allow ( slot, right )`, `allowed ( slot, right )`, `voice ( slot, talks, hears )` and `remove ( slot )`; what they send to the engine through `engine::seat_ask`; see [networking.md](networking.md#what-a-player-may-do) |
| `replay` | For tick systems: `mark ( name, before, after )` marks a moment in the recording being made; see [networking.md](networking.md#marking-moments-in-a-recording) |
| `sound_request`, `sound_act` | What the `sounds` calls send to the engine through `engine::sound_ask`: the act (`PLAY`, `PLAY_AT`, `CHOOSE`, `BUS_GAIN`, `BUS_MUTE`, `EFFECT`, `EFFECT_ENABLE`, `MUSIC`, `MOOD`, `SCORE`, `SCORE_END`, `PART`, `LAYER`, `HIT`), a name, a bus, a value, a pitch, a fade in seconds, an effect's setting, a place with its reach, and the frame it happens on |
| `sqrt`, `abs`, `min`, `max`, `clamp`, `sin`, `cos`, `atan2` | Math. `sqrt` is the processor's exact instruction; `sin`, `cos` and `atan2` are the engine's own functions, so a module gets the same bits as the engine on every system |
| `text`, `buffer < type >` | Words, and a list of any plain type, that a component keeps in the world's store. They are saved, copied with their entity and freed with it. `kept` reads and changes them |
| `kept` | A parameter of any system: `words ( text )` and `items ( list )` read, `count ( list )` tells how many there are. `write ( text, words )`, `add ( list, value )`, `insert ( list, index, value )`, `remove ( list, index )`, `resize ( list, count )` and `clear ( list )` change them, and `change ( list )` gives the items to write in place. A change needs the component without `const`. What `items`, `change` and `resize` give is good until that list changes again. A system that runs `ahead` or is split across cores can only read |
| `asset` | A file of the game, held by its id: `valid ( )` and `==`. It is a plain value, so it can be copied, kept, sent and saved, and it still finds its file after the file is moved or renamed. A scene writes it as the file's path, and the inspector picks it from the game's files; a field named `picture`, `model`, `sound`, `font` or `map`, or ending in `_picture` and so on, offers only that kind |
| `assets` | A parameter of any system: `find ( path )` gives the `asset` of a file, and one that is not valid when the game does not have it; `path ( asset )` gives the path back. A part of a picture (`"hero.png#grid=16x16"`) is found when a scene uses it. `load`, `drop`, `state`, `ready` and `left` load files before they are needed ([below](#loading-files-ahead)) |
| `parts` | A parameter of any system, for a game that [ships in parts](ship.md#parts): `fetch ( name )` gets a part from the web and may be called every frame, `state ( name )` says whether it is `ABSENT`, `COMING`, `READY` or `FAILED`, and `ready ( name )` whether it is there. `share ( name )` goes from 0 to 1, `got ( name )` and `size ( name )` are in bytes. `stop ( name )` stops a download, which keeps what it has, and lets a failed one be tried again. A server and the editor have every part from the start. |
| `rows < type >` | A parameter of any system: the rows of a data table, read from a file of the game ([below](#data-tables)) |
| `tables` | A parameter of any system: finds a row by its key in any data table ([below](#data-tables)) |
| `query < parts... >` | A system's view of the entities holding its parts; `const type&` reads, `type&` writes. `find ( entity )` gets one entity's row |
| `commands` | Deferred changes: `create < types... > ( )`, `place ( pattern )`, `destroy`, `add`, `remove`, `set`, `attach`, `detach`, `turn_off`, `turn_on`, `tag`, `untag`, and `fill ( which, component, component.list, values, count )` for a component's list; `read ( list )` gives a list's values; see [placing patterns](#placing-patterns-while-the-game-runs) and [world.md](world.md) |
| `family`, `family_facts`, `placed` | A parameter of any system: the `parent`, `children` and `top` of an entity, and `where` it is in the world; see [world.md](world.md#parents-and-children) |
| `tags` | A parameter of any system: `has ( entity, name )`, `first ( name )`, `count ( name )`, and `all ( name )` to walk every entity with a tag of the project; see [world.md](world.md#tags) |
| `follow` | Keeps an entity beside, turned like or facing up to four others; see [world.md](world.md#following-other-entities) |
| `view_layer`, `camera_layers` | The layer an entity is drawn on (`layer`), and the layers a camera draws (`draws`, one bit each, `LATHE_LAYERS_ALL` for all of them); see [play.md](play.md#what-each-camera-draws) |
| `switched_off`, `resting` | The tags of an entity that is off, and of everything off with it; see [world.md](world.md#turning-entities-off) |
| `events < type >`, `emit < type >` | Reading last phase's events, and sending one, now or [after a time](simulation.md#doing-something-later). A [`hit_3d`](physics.md#shots-and-blows) and a [`deed_sent`](deeds.md) wait for the next `tick` phase, whichever phase sends them |
| `gained < component >`, `lost < component >` | The entities that gained or lost a component or tag since the system last ran; see [simulation.md](simulation.md#when-a-component-comes-or-goes) |
| `resource < type > ( context, write )` | A world resource |
| `type_info`, `field_info`, `system_info`, `query_info`, `registry`, `engine` | Registration, and the table of engine calls |

A query is walked with a range-based `for`, and each row unpacks into references:

```
for ( auto [ at, how ] : things )
	at.value.x += how.speed * now.step;
```

`find ( entity )` gets the row of one entity, for a component that links to another entity. It says no when the entity is gone or lacks one of the query's parts:

```cpp
for ( auto [ position, eyes ] : views ) {

	auto found = walkers.find ( eyes.body );

	if ( !found )
		continue;

	auto [ walker ] = *found;

	if ( walker.crouched )
		position.value.y = eyes.crouched;

}
```

It goes straight to the entity, however many there are. A system split over several workers finds only the entities of its own chunk through its first query, and every entity through the others.

Rows are walked chunk by chunk; inside a chunk each part is a plain array, so the loop is a loop over arrays and never calls the engine. The header declares `std::tuple_size` and `std::tuple_element` itself for its own row type, which is all structured bindings need.

## Marks on fields

Marks in front of a field tell the editor how to show it:

```cpp
struct [[lathe::component]] engine {

	[[lathe::range ( 0, 40 ), lathe::unit ( "m/s" ), lathe::tip ( "Top speed on a dry road" )]] float speed = 12.0f;
	[[lathe::hidden]] int32_t gear = 0;

};
```

![A cart selected in the scene, its own component in the Inspector with units after the speed and the load](../media/field-marks.png)

| Mark | What it does |
| --- | --- |
| `range ( least, most )` | Typing and dragging in the Inspector stop at both ends, and a drag of 200 pixels crosses the whole range |
| `unit ( "m/s" )` | Shown after the number |
| `tip ( "..." )` | Shown when the pointer rests on the field's name |
| `object ( weapon )` | On a `lathe::asset`: the field takes one of a struct's [objects](#one-file-for-each-object), and picking lists only those |
| `translated` | On a `lathe::text`, or a `const char*` of a row: the field holds the key of a text in the [string tables](interface.md), and gathering texts finds it |
| `typed` | On a field of a resource: it can be read and set by typing its name while the game plays; see [Commands and settings to type](#commands-and-settings-to-type) |
| `hidden` | Leaves the field out of the Inspector; it is still saved |
| `saved ( off )` | Leaves the field out of [saved games](#saving-the-game): loading one gives it the value the code starts it with. Scenes, rewinding and recordings still keep it |
| `was ( old_name )` | Reads scenes from before the field was renamed; see [Types that change](#types-that-change) |
| `replicated ( off )`, `replicated ( step ( 0.01 ) )` | Keeps a field at home, or rounds it before it is sent |

A range is for editing only: game code, scene files and actions can still set any value. Marks can change while the game runs, and the Inspector shows the new ones after the next swap.

## Commands and settings to type

A field of a resource marked `lathe::typed` is a setting that can be typed while the game plays, and an event marked with it is a command:

```cpp
struct [[lathe::resource]] weather {

	[[lathe::typed, lathe::range ( 0, 20 ), lathe::tip ( "How hard it blows" )]] float wind = 2.5f;
	int32_t storms = 0;

};

struct [[lathe::event, lathe::typed ( "Drops crates into the yard" )]] drop_crates {

	int32_t count = 1;
	float height = 3.0f;

};
```

| Line | What it does |
| --- | --- |
| `weather.wind` | Says what the setting is |
| `weather.wind 9` | Sets it; a value outside its `range` is refused |
| `drop_crates` | Sends the event with the values its struct starts with |
| `drop_crates 5 2.5` | Fills its fields in order |
| `drop_crates height=2.5` | Fills one by name |

Quotes hold a value with spaces together. A command is an ordinary event, so any system that takes `lathe::events < drop_crates >` hears it on the next tick. A setting changes at once, between two ticks. In the editor, going back in time and forward again types the same lines at the same ticks.

Type them in the [Console view](editor.md) while the game plays, with `play_type line="weather.wind 9"` from a script or an agent, or in a [shipped game's console](ship.md#the-console-in-a-shipped-game). `play_commands` lists them all.

## Text and lists

A `lathe::text` or `lathe::buffer < type >` field of a component is kept by the world: it is saved in the scene, copied with its entity, rewound with it and freed with it. A list holds numbers, truths, vectors, entities, files or a struct of those marked `[[lathe::value]]`; a list of text, or of anything that keeps text or lists itself, is refused when the code is built.

```
struct [[lathe::component]] patrol {

	lathe::buffer < lathe::vector3 > route;
	lathe::text says;
	int32_t next = 0;

};

[[lathe::system ( tick )]]
void walk ( lathe::query < const lathe::position&, patrol& > guards, lathe::kept kept ) {

	for ( auto [ at, one ] : guards ) {

		auto route = kept.items ( one.route );

		if ( one.next >= route.count ( ) )
			continue;

		float x = route [ one.next ].x - at.value.x;
		float z = route [ one.next ].z - at.value.z;

		if ( x * x + z * z < 0.01f )
			one.next = ( one.next + 1 ) % route.count ( );

	}

}
```

The Inspector [edits a list item by item](editor.md#lists), and a scene writes it as one readable line. Keep an index rather than a pointer from one tick to the next, since the items may move when the list changes.

### Maps

A `lathe::map < key, value >` field looks things up by a key: a price by item, a score by player. Each key is there once, and the entries are always in the order of their keys, so a walk through a map gives the same order on every machine.

```cpp
enum class goods { BREAD, ROPE, LAMP };

struct [[lathe::component]] stall {

	lathe::map < goods, int32_t > prices;
	lathe::map < lathe::entity, int32_t > owed;

};

[[lathe::system ( tick )]]
void sell ( lathe::query < stall& > stalls, lathe::events < purchase > bought, lathe::kept kept ) {

	for ( const purchase& one : bought )
		for ( auto [ here ] : stalls ) {

			const int32_t* price = kept.find ( here.prices, one.what );
			const int32_t* before = kept.find ( here.owed, one.who );

			if ( price )
				kept.set ( here.owed, one.who, ( before ? *before : 0 ) + *price );

		}

}
```

| Call | What it does |
| --- | --- |
| `find ( map, key )` | The value, or null when the key is not there |
| `has ( map, key )` | Whether it is there |
| `set ( map, key, value )` | Adds the entry, or replaces its value |
| `remove ( map, key )`, `clear ( map )` | Takes one entry out, or all of them |
| `items ( map )`, `count ( map )` | The entries in order, each with a `key` and a `value` |

![A stall's Prices in the Inspector: four entries, each with its item in a dropdown, its price in a field and a button that removes it](../media/map-field.png)

The Inspector shows a map as one row per entry, with the key on the left and the value on the right.

A key is a whole number, an enum, an entity or a file. A value is anything a list can hold. Text cannot be a key; use an enum, or the number of a row in a [data table](#data-tables). What `find` returned is good until the map changes. An entry whose entity is gone can no longer be found, and is not saved.

A scene writes each entry as its own line, key first, `@4 game::stall.prices 1 12`. Two people who add different entries can merge their scenes; when both added the same key, the scene names the line instead of picking one.

## Loading files ahead

A picture, model or sound is read from disk the first time something shows or plays it. To have it there beforehand, load it by its handle:

```cpp
[[lathe::system ( tick )]]
void load_ahead ( lathe::query < arena& > arenas, lathe::assets files ) {

	for ( auto [ one ] : arenas ) {

		one.boss_ready = files.load ( one.boss ) == lathe::asset_state::READY;
		one.left = files.left ( );

	}

}
```

| Call | What it does |
| --- | --- |
| `load ( asset )` | Asks for the file and returns its state at once. Asking every tick is fine; the file is read once, on other threads |
| `state ( asset )`, `ready ( asset )` | The state without asking for it: `ABSENT`, `LOADING`, `READY`, or `MISSING` when the file is not there or cannot be read |
| `left ( )` | How many of the files the game asked for are still loading, for a loading screen |
| `read ( asset )` | What is in the file, whatever its kind ([below](#reading-any-file)) |
| `drop ( asset )` | Says the game no longer needs it. It stays for the `keep` time of the [project](simulation.md), so going back and forth does not load it again, and is freed once nothing draws or plays it |

Loading a `.scene` or a data file loads the pictures, models and sounds it names, and those are dropped with it. The scenes a scene leads to are not loaded. Stopping the game drops everything it loaded.

A picture or model that is still loading is not drawn, and a `sound_3d` starts when its file is ready, so the frame never waits for the disk. A sound played by name waits for its file, and so does the animation of a model, which has to give the same result on every run.

How soon a file is ready depends on the disk. Use it for what is shown and heard, not for the rules of a game that has to run the same on every machine or in a replay. On a server without pictures or sound every known asset is `READY`.

### What is loaded

![The Loaded Ahead view: the pictures, models and sounds a game asked for under a bar for each kind, with their size, when each one loaded, its state and what wants it](../media/loaded-ahead.png)

Window > Debug > Loaded Ahead (`view_show view=ahead`) lists the files the running game loaded ahead (`src/workshop/views/ahead`), under a bar for each kind that folds them away. The bar beside each file starts when its loading began and is as long as it took, so files loaded at the same time lie under each other; resting on it gives the milliseconds. The state is loading, ready, what went wrong, or how soon a file the game let go is freed. Wanted by names the game, or the scene or data file that needs it, and a click on a row lists all of them.

`files_ahead` gives the same list as text. Files that are read when they are first shown or played, without being asked for, are not in it.

### Reading any file

`read` gives the bytes of any file in the game's folder, for levels, dialogue or data in a form of the game's own:

```cpp
[[lathe::system ( tick )]]
void tell ( story& told, lathe::assets files ) {

	lathe::file_data words = files.read ( files.find ( "data/story.txt" ) );

	if ( words.valid ( ) )
		told.letters = count_letters ( words.text ( ), words.size );

}
```

`bytes` and `size` are what the file holds, and `text ( )` is the same as text that ends with a zero. The first `read` of a file waits for the disk; after a `load` that is `READY` it does not. The file then stays in memory until `drop` or the end of the game, so reading it every tick costs nothing. What `read` gave is good for the tick it was asked in. Saving the file while the game runs gives the new contents on the next tick. The whole file is there on the first try, so unlike `load` this can be used for the rules of a game.

A file of any kind ships when the game's code has its path in quotes. Rows of values are better kept in [data tables](#data-tables).

## Data tables

Values a designer tunes, such as weapons, waves or prices, belong in a table rather than in code. A struct with the `row` attribute, in a header of the game's code, is one row of a file, and `lathe::rows` reads them:

```cpp
enum class element : uint8_t { NONE, FIRE, ICE };

struct [[lathe::row ( "data/weapons.csv" )]] weapon {

	const char* title = "";
	float damage = 1.0f;
	element kind = element::NONE;
	lathe::vector3 offset;
	lathe::asset picture;

};

[[lathe::system ( tick )]]
void fire ( lathe::query < shooter& > shooters, lathe::rows < weapon > weapons ) {

	const weapon* bow = weapons.find ( "long bow" );

}
```

```
name,title,damage,kind,offset.y,picture
sword,The Blade,12.5,,,art/sword.png
long bow,,7,fire,0.5,art/bow.png
```

`count ( )`, a range-based `for` and `find ( key )` reach the rows, and `key ( row )` gives a row's key. A pointer to a row is good for the tick or frame it was asked in.

| File | Rows |
| --- | --- |
| `.csv`, `.tsv` | A line each; the first line names the columns, and the first column is the key. [Files from Excel](importing.md#tables) are read as they are |
| `.json` | A list of objects, whose first value is the key, or an object that holds one object for each key. Comments and trailing commas are fine |
| `.xml` | The elements inside the outermost one; attributes and elements with only text in them are values |

A column fills the field with its name, or the one that had that name before (`lathe::was`). `offset.y` reaches a value inside another, `shots.0` a place in an array, and one column can fill all of them with spaces between the values. A color can be `#ff8000` or `#ff8000c0`, a choice goes by its name in the enum, and a file by its path from the game's folder. An empty value leaves what the code gives the field, and a column no field has is left out with a note. A value that does not fit, a key that is there twice or a file that is missing is an error that names the line, the column and the row.

A `lathe::curve` field takes a curve of up to eight keys in one value, each a place from 0 to 1 and a level with a colon between them. A table whose rows are curves keeps what changes over a distance, a time or a level of the game in one file:

```cpp
struct [[lathe::row ( "data/recoil.csv" )]] recoil {

	lathe::curve climb;
	lathe::curve damage;
	float reach = 50.0f;

};

float damage_at ( const recoil& of, float distance ) {

	return lathe::curve_level ( of.damage, distance / of.reach );

}
```

```
name,climb,damage,reach
rifle,0:0 0.3:0.8 1:1,0:36 0.5:30 1:12,60
pistol,0:0.4 1:0.4,0:24 1:8,25
```

A bag, a pickup or a quest keeps only the number of a key, and swords, potions and keys may each have a table of their own. `lathe::tables` finds the row in whichever table has it:

```cpp
void game::weigh ( lathe::query < hero&, const lathe::bag& > heroes, lathe::tables all ) {

	for ( auto [ who, bag ] : heroes ) {

		who.load = 0.0f;

		for ( const lathe::bag_slot& slot : bag.slots ) {

			lathe::table_row kind = all.find ( slot.what );

			who.load += float ( kind.number ( "weight" ) ) * float ( slot.count );

			if ( const weapon* blade = kind.as < weapon > ( ) )
				who.armed = who.armed || blade->damage > 0.0f;

		}

	}

}
```

`number`, `words` and `file` read a field by its name, `offset.y` and `shots.0` included, and give the fallback when the table has no such field; `has` asks for one. `words` of a choice is its name. `as` gives the row itself when it is of that type, and `table` the name of its struct. When two tables have the same key, the one whose struct comes first by name counts, so keep the keys of things that go into one bag apart. Reading by name is slower than a field of the struct: fine for the slots of a bag, not for thousands of rows a frame.

Rows are read when the project opens and cannot be changed by the game. Saving the file while the game runs gives it the new rows on the next frame; when the file has a mistake, the rows from before stay. The rows are not part of the world, so a recording or a networked game has to run with the same files. Shipping packs the table and every file it names.

The Table view shows and changes a table ([editor.md](editor.md#data-tables)).

### One file for each object

When the attribute names a folder, with a `/` at its end, every `.json` file in it is one object. That suits things with many fields that different people work on at once, such as the characters or items of a large game:

```cpp
struct [[lathe::row ( "data/weapons/" )]] weapon {

	const char* title = "";
	float damage = 1.0f;
	element kind = element::NONE;
	lathe::asset picture;

};
```

`data/weapons/bows/long.json`:

```json
{
  "title": "Long bow",
  "damage": 7
}
```

The game reads the objects with `lathe::rows` as it reads a table. An object's key is its path in the folder without the ending, so this one is `weapons.find ( "bows/long" )`, and the objects are in order of their keys. A file holds only what differs from the code: a change to a field's value in the struct reaches every object that leaves the field out. Fields are named as the columns of a table are, and a value that does not fit is an error that names the file and the field. A folder that is not there holds no objects.

A component says which object it uses with a field that takes one, and `find` gives the object the field holds, or none:

```cpp
struct [[lathe::component]] guard {

	[[lathe::object ( weapon )]] lathe::asset carries;

};

void game::guards_strike ( lathe::query < const guard& > guards, lathe::rows < weapon > weapons ) {

	for ( auto [ guard ] : guards ) {

		const weapon* held = weapons.find ( guard.carries );

		if ( held )
			strike ( held->damage );

	}

}
```

A click on an object in the Content view shows it in the inspector ([editor.md](editor.md#data-objects)).

## Importers

A file no reader of the engine knows can come in through one the game's code has. A function with the `importer` attribute says what it makes and which ending it reads:

```cpp
[[lathe::importer ( model, "hut" )]]
void read_hut ( const lathe::import_source& from, lathe::import_result& into ) {

	lathe::import_words words = from.words ( );

	while ( words.next ( ) ) {

		lathe::vector3 points [ 3 ];
		lathe::import_mesh side;

		if ( !words.is ( "tri" ) || !words.number ( points [ 0 ] ) || !words.number ( points [ 1 ] ) || !words.number ( points [ 2 ] ) )
			return into.fail ( "a line is tri and nine numbers", words.line );

		side.name = "Side";
		side.points = points;
		side.count = 3;
		side.picture = "brick.png";
		into.mesh ( side );

	}

}
```

From then on a `.hut` file is a model like any other. Import takes it, the Content view shows it, it is placed in a scene, has a model's [import settings](importing.md#import-settings) and an id that stays when it moves, is loaded ahead, cached, [checked](importing.md#checks) and shipped. Saving the file updates the editor and the running game, and so does saving the importer's own code: every file it reads is imported again.

| Makes | Through | Then the file is |
| --- | --- | --- |
| `picture` | `into.picture ( width, height, pixels )`, once: four bytes a pixel in sRGB, or a `lathe::vector4` a pixel in linear light, from the top left | A picture |
| `model` | `into.mesh ( ... )`, once for each mesh: points in meters with Y up, three corners a triangle, counterclockwise from the front. Without `corners` each three points are a triangle. Without `normals` faces are flat, or rounded with `smooth`. `picture` is a file beside the model | A model |
| `sound` | `into.sound ( channels, rate, samples, frames )`, once: the channels of a frame side by side, from -1 to 1 | A sound |
| `data` | `into.data ( bytes, size )`, as often as needed: the pieces are joined | What `assets.read` gives the game's code |

`from` holds the file's `name`, `bytes` and `size`. `read ( at, value )` copies a value out of a binary file and is false past its end. `words ( )` walks a text file: `next` goes to the next line that is not empty, `is` takes a word when it is the one asked for, `word` takes any word or one in quotes, `number` takes a number or a vector, and `done` is true at the end of the line.

`into.fail ( words, line )` refuses the file. The reason stands in the Output view under Imports and in the project's checks, and a ship that needs the file stops with it. A mesh with a corner that is not there, or an importer that gives nothing, is refused the same way.

One function may read several endings, `importer ( picture, "dots", "dot2" )`. An ending the engine reads itself is refused when the code is built.

Imports run on several threads at once and their results are kept, so an importer works from its file alone: no globals and no other files. Pictures are the exception, named by a mesh and read by the engine. Any change to the module's code imports its files again, since the engine cannot know which change matters. In a large project, give the importer a version, `importer ( model, "hut", version ( 2 ) )`: then its files are imported again only when that number changes.

## Checks of your own

The project's [checks](importing.md#checks) find files that are missing or damaged. What else is wrong in a game only its own code can tell, with a function that has the `check` attribute and the ending of the files it looks at:

```cpp
[[lathe::check ( "csv" )]]
void costs ( const lathe::import_source& from, lathe::check_notes& notes ) {

	int32_t line = 1;

	for ( int64_t i = 0; i < from.size; i++ ) {

		if ( from.bytes [ i ] == '-' )
			notes.say ( "a cost is below zero", line );

		line += from.bytes [ i ] == '\n' ? 1 : 0;

	}

}
```

`from` is what an importer gets, except that its `name` is the file's path in the game, so a check can also hold files to a way of naming or to a folder. `notes.say ( words, line )` says one thing that is wrong, up to 100 for a file; without a line it is about the whole file. One function may look at several endings, `check ( "scene", "pattern" )`, those the engine reads included, and an ending may have several checks.

What they say stands with the rest in the Output view under Checks and in `content_check`. Game's checks in the project's settings turns them off or lets them stop a ship. A file is looked at again when it changes or when the module's code does; with a version, `check ( "csv", version ( 2 ) )`, only when that number changes. Checks run on several threads at once, so a check works from its file alone.

## Tests that play the game

A function with the `test` attribute plays the game for a moment and says whether it did what it should:

```cpp
[[lathe::test ( "The player walks right", scene ( "project/Kite.scene" ) )]]
void walks_right ( lathe::trial& at ) {

	lathe::entity who = at.named ( "Player" );
	float before = at.look < lathe::position_2d > ( who )->value.x;

	at.hold ( "move", 0.5, 1.0f, 0.0f );
	at.pass ( 1.0 );

	float after = at.look < lathe::position_2d > ( who )->value.x;

	at.check ( after > before + 1.0f, "the player went from {} to {}", before, after );

}
```

Every test gets a world of its own, with all the game's systems, that nothing else sees. It starts with the scene the test names, by its path from the game's folder, or empty without `scene`. Time stands still until the test lets it pass, and as fast as the computer can, so a minute of play takes a moment:

| Call | What it does |
| --- | --- |
| `at.step ( )`, `at.step ( 10 )`, `at.pass ( 1.5 )` | Runs one tick, ten ticks, or a second and a half of game time |
| `at.until ( 5.0, [ & ] ( ) { return ...; } )` | Runs until something is so, for at most five seconds, and says whether it was |
| `at.hold ( "move", 0.5, 1.0f, 0.0f )`, `at.press ( "jump" )` | Gives input through the project's action file. The input counts while time passes; a last number picks the player |
| `at.create < a, b > ( )`, `at.place ( "crate" )` | Makes an entity at once and returns it |
| `at.change ( )` | The commands a system has: `set`, `add`, `destroy` and the rest |
| `at.all < a&, const b > ( )` | A query, for a `for` loop |
| `at.named ( "Player" )`, `at.look < a > ( who )` | Finds an entity by name, and reads a component of it |
| `at.resource < a > ( )`, `at.heard < a > ( )` | A resource, and the events of the last tick |
| `at.check ( held, "words {}", value )` | Fails the test when `held` is false, and says so with the file, line and tick. The test goes on; it returns `held` |

A fault the game logs during a test fails it too, unless the test asks for `at.faults ( )`, which says they were expected. A test that takes more than 60 seconds of game time fails and is cut short; `most ( 300 )` in the attribute gives it more. Two runs of a test do the same, because the world is deterministic.

### Tests of menus

A test can also use the game's [interface](interface.md) as a player does. A widget goes by its path, `options/Resume`, by the end of it, or by the words it shows:

```cpp
[[lathe::test ( "The options remember the volume" )]]
void options ( lathe::trial& at ) {

	at.click ( "Options" );
	at.slide ( "volume", 0.25f );
	at.write ( "name", "Ada" );
	at.click ( "Back" );
	at.check ( !at.find ( "options" ), "the options are still open" );
	at.click ( "Options" );
	at.check ( at.find ( "name" ).holds ( "Ada" ), "the name is {}", at.find ( "name" ).value );

}
```

| Call | What it does |
| --- | --- |
| `at.find ( "Resume" )`, `at.find ( "volume", lathe::ui_kind::SLIDER )` | Says whether a widget is there, and its words, value, place, and whether it is on, enabled or focused |
| `at.click ( "Resume" )` | Scrolls to it, moves the mouse there, presses and lets go |
| `at.slide ( "volume", 0.25f )` | Moves a slider to a share of its way |
| `at.write ( "name", "Ada" )` | Replaces a field's text and presses Enter |
| `at.drag ( "sword", "slot 3" )`, `at.drag ( "map", 40.0f, 0.0f )` | Drags a widget onto another, or by pixels |
| `at.steer ( 0.0f, 1.0f )`, `at.confirm ( )`, `at.back ( )` | Moves the focus, confirms and goes back as a pad does |
| `at.screen ( 2340.0f, 1080.0f )` | Lays the interface out for another screen than the project's window |

These go through the same mouse, keys and focus as a real player, one frame and one tick for each step, so a widget that is missing, turned off, off the screen, under another screen or covered fails the test and says which it is. From the first of these calls on, the game's frame and draw systems run after every tick of the test; before it they do not run. Nothing is painted.

### Tests of online games

`serve` turns the test into a networked game: a server and as many players as asked for, 1 to 32, each with its own copy of the scene, all in one process. From then on `at` is the server, and `player ( 0 )`, `player ( 1 )` and so on give each player's own game, on which everything above works too:

```cpp
[[lathe::test ( "Players see each other run" )]]
void run_online ( lathe::trial& at ) {

	at.serve ( 2, { .delay = 40.0, .jitter = 5.0, .loss = 0.05 } );

	lathe::trial one = at.player ( 0 );
	lathe::trial two = at.player ( 1 );

	one.hold ( "run", 1.0 );
	at.pass ( 1.5 );
	at.check ( distance_run ( at, 0 ) > 0.9, "the server has {}", distance_run ( at, 0 ) );
	two.check ( distance_run ( two, 0 ) > 0.9, "the other player sees {}", distance_run ( two, 0 ) );
	two.click ( "Ready" );

}
```

- `serve` comes before the first tick, since the game starts anew on every side with the test's scene and what the test made so far. It returns once every player is in and has the server's world, a few ticks later.
- `delay` and `jitter` are milliseconds each way and `loss` is from 0 to 1, for everyone; `seed` picks which packets are lost.
- `step`, `pass` and `until` run everybody, whichever side they are called on. `tick` is the server's tick.
- `hold`, `press` and `leave` are for players. `leave` ends that player's connection as if they had quit.
- `all`, `resource`, `look` and `named` read the copy of that side. What a test changes in a player's copy stays there.
- A failed check says whose it was: `player 1: the other player sees 0.2`.
- The project's [settings for online games](networking.md) apply, including `together`.

### Tests of pictures

`picture` draws the game as it stands and compares it with a picture kept in the project:

```cpp
[[lathe::test ( "The shop looks right", scene ( "project/Shop.scene" ) )]]
void shop ( lathe::trial& at ) {

	at.screen ( 640.0f, 360.0f );
	at.pass ( 0.5 );
	at.picture ( "open" );
	at.picture ( "with a clock", { .far = 0.06f, .share = 0.002f, .leave = { { 560.0f, 8.0f, 72.0f, 24.0f } } } );

}
```

| Rule | Start | Meaning |
| --- | --- | --- |
| `far` | 0.04 | how far apart two pixels may look, where black and white are 1 apart |
| `share` | 0.001 | the share of pixels that may be further apart than that |
| `leave` | none | up to 8 rectangles in pixels, `x`, `y`, `width` and `height`, that are not compared |

- The kept pictures are `tests/<name in code>/<picture>.png` in the game's folder and belong in version control. What a test drew last is in `.lathe/tests`, beside a picture of the difference: gray where the two agree, orange to white where they do not.
- The first run of a picture fails, because nothing is kept yet. Look at it and accept it, in the [Tests view](editor.md#the-tests-view), with `test_accept`, or with `lathe test --accept`.
- Both pictures are blurred by about what an eye blurs, color more than light, before they are compared, in a space where equal distances look equally different. With the starting rules a few stray pixels pass, up to one in a thousand.
- A test's pictures are always drawn on the processor, whatever the computer draws with, so another graphics card does not change them. A shot of 480 by 270 takes some 25 ms in a simple scene; a large 3D one takes seconds, so keep test pictures small with `screen`.
- In an online test each player draws a picture of their own.

### Running them

The [Tests view](editor.md#the-tests-view) runs them, and so do `test_run` and, on a build server:

```
lathe test --project game/project/game.lathe [--only walks] [--report results.xml] [--accept]
```

It builds the module, runs the tests, prints each with what failed, and ends with 1 when any did. `--only` takes a part of a name or title. `--report` writes the results as JUnit XML. Shipping leaves tests out of the game's list, and a shipped game never runs them.

## Actions of your own

Work that is done over and over in the editor can become an action of the game. A function with the `action` attribute is added to the editor's menus, the finder, the shortcuts, `lathe do` and the MCP tools as soon as the code is built:

```cpp
[[lathe::action ( "Ring of posts", tip ( "Puts posts in a ring under each selected entity" ), menu ( "Level" ), keys ( "Ctrl+Alt+R" ) )]]
void ring_of_posts ( lathe::desk& at, int32_t count = 8, float radius = 3.0f, const char* name = "Post" ) {

	if ( at.selected_count ( ) == 0 )
		return at.refuse ( "select what the posts go around" );

	for ( int32_t i = 0; i < at.selected_count ( ); i++ ) {

		for ( int32_t post = 0; post < count; post++ ) {

			float turn = 6.2831853f * post / count;
			lathe::vector3 place = { radius * lathe::cos ( turn ), 0.0f, radius * lathe::sin ( turn ) };

			if ( !at.run ( "entity_create_3d kind=cylinder parent=@{}", at.selected ( i ) ) )
				return at.refuse ( "{}", at.answer ( ) );

			const char* made = at.answer ( );

			at.run ( "field_set id={} field=position.value values={}", made, place );
			at.run ( "entity_rename id={} name={}", made, name );

		}

	}

	at.say ( "{} posts placed", count * at.selected_count ( ) );

}
```

![The game's own Level menu open over a sundial, with the ring of posts it placed around it](../media/game-actions.png)

`run` takes any [action of the editor](editor.md#actions), written as in the Console, with a value for each `{}`. Text is quoted for you, and a vector, a color or a rotation is written as its numbers. It is false when the command was refused. `answer ( )` is what the command gave back, such as the id of the new entity, or the reason it was refused; it can be kept until the action is done. `selected` goes through what was selected when the action began, even when a command selects something else.

Everything the action changes in the scene is one undo step under its title. `refuse` stops it with a reason and takes all of it back. `say` is what people read when it is done.

The parameters after the desk are the action's arguments: `float`, `double`, `int32_t`, `bool` or `const char*`. One with a default can be left out, so an action that has a default for each runs straight from its menu. One without is asked for in the finder.

| Part | Gives |
| --- | --- |
| `"Ring of posts"` | The title in the menu, the finder and the undo list |
| `tip ( "..." )` | The sentence shown with it, also to an MCP client |
| `menu ( "Level" )` | Its menu, or a group in one as in `menu ( "Entity/Level" )`. Without it, the Game menu |
| `keys ( "Ctrl+Alt+R" )` | Its shortcut, which each person can change like any other |

Its name is the function's with its namespace in front, in lowercase: `level::ringOfPosts` is `level_ring_of_posts` in the Console and `lathe_level_ring_of_posts` over MCP. A name the editor already has is left out, and the editor says so.

An action works on the open scene and has no world of its own to query. While it runs it cannot open another scene or build the game's code. Actions are part of the editor only; a shipped game never runs them.

## Objects your code builds in the editor

A builder makes objects from a component while you edit: a fence from its length, stairs from their height, a street from its number of houses. The component is in a header, as always:

```cpp
struct [[lathe::component]] fence {

	int32_t posts = 6;
	float gap = 1.5f;

};
```

The builder is a function with the `builder` attribute that takes the desk and the component:

```cpp
[[lathe::builder ( "Fence", tip ( "Posts in a row" ) )]]
void build_fence ( lathe::desk& at, const fence& what ) {

	if ( what.posts > 200 )
		return at.refuse ( "a fence has at most 200 posts" );

	for ( int32_t post = 0; post < what.posts; post++ ) {

		lathe::vector3 place = { what.gap * post, 0.5f, 0.0f };

		if ( !at.run ( "entity_create_3d kind=cylinder parent=@{}", at.owner ( ) ) )
			return at.refuse ( "{}", at.answer ( ) );

		at.run ( "field_set id={} field=position.value values={}", at.answer ( ), place );

	}

}
```

![A winding staircase of 24 steps in the scene view, listed under its entity, and the component it is built from in the inspector](../media/builders.png)

Add `fence` to an entity and the posts are there. Change `posts` in the inspector, by a drag, in the Console or over MCP, and the old posts make way for new ones in the same undo step. Take the component off, or destroy the entity, and they go too.

`owner ( )` is the id of the entity it builds for. What a builder makes without a parent is put under that entity, so positions count from there. `run`, `answer` and `refuse` work as in an [action](#actions-of-your-own). When a builder refuses, the objects from before stay and the editor says why.

A builder may take several components, `const fence& what, const paint& color`. It then runs for entities that have all of them, and again when any of them changes. Builders may build things that other builders build from, up to eight deep.

| Action | Does |
| --- | --- |
| `builders_run [id=@id]` | Builds again for one entity, or without `id` for all of them. Use it after changing a builder's code, which leaves the scene as it is |
| `builders_release [id=@id]` | Turns what was built into ordinary objects and takes the component it was built from off the entity. Without `id`, for the selected entities |

Both are in the Entity menu under Built objects. The objects are saved in the scene like any other, each with a `built` component that names its entity, so a shipped game has them without running the builder. You can also change a built object by hand: move it, give it another model, add or remove a component, or delete it. The components you changed are named in `built.touched` and stay as you left them when the object is built again, the rest follows the builder, and a deleted object is not made again. The editor knows an object by its number in the order the builder makes them, so a builder that makes other objects, or fewer, can move or lose such a change. **Undo changes by hand** (`builders_reset id=@id`) takes them back, for one object or for all of an entity. Links to a built object from elsewhere last until it is built again. An object of your own that you put under a built one is kept and moves to the entity.

## Windows of your own in the editor

A function with the `window` attribute draws a window for the people who make the game: a list of what is wrong with a level, a panel of buttons, numbers to try out.

```cpp
[[lathe::window ( "Level check", tip ( "What a level needs before it is played" ) )]]
void level_check ( lathe::pane& at ) {

	int32_t lamps = at.find ( "light_3d" );
	double& most = at.keep ( "most", 40.0 );

	at.heading ( "Lamps" );
	at.slider ( "At most", most, 1.0, 100.0 );

	if ( lamps > most )
		at.warning ( "{} lamps are too many", lamps );

	for ( int32_t i = 0; i < lamps; i++ ) {

		uint64_t lamp = at.found ( i );

		at.begin_row ( );

		if ( at.button ( "Go to" ) )
			at.run ( "selection_set ids=@{}", lamp );

		at.words ( "{} at {}", at.name ( lamp ), at.read ( lamp, "position.value" ) );
		at.end_row ( );

	}

}
```

Open it with Window, Project, Game Windows. A game with several picks between them at the top, and `window_show name=level_check` goes to one. The view docks, floats and is kept in workspaces like any other.

The function runs again for every picture the editor draws while its window is open, so it says what to show now and keeps nothing itself. What people set goes in `keep`, a number under a name, or in `text`, whose words the editor keeps; both last until the editor closes. Keep it quick: what it does counts against the editor's own speed.

`check`, `number` and `slider` change the value they are given. To show and change something in the scene, read it with `read` and write it with `run`:

| Call | Does |
| --- | --- |
| `find`, `found` | Every entity that has a component, by the component's name |
| `selected_count`, `selected` | What is selected |
| `name`, `read` | An entity's name, and one of its fields as it stands in the scene file |
| `run` | Any [action of the editor](editor.md#actions), after the picture is drawn. Each is an undo step of its own; for many changes in one step, run an [action of your own](#actions-of-your-own) |
| `answer` | What the last of them gave back, one picture later |

While the game plays, `find`, `name` and `read` look at the running game. A shipped game never runs windows.

## An inspector of your own for a component

A function with the `inspector` attribute decides how one component of the game looks in the inspector. It takes the [pane](#windows-of-your-own-in-the-editor) and the component:

```cpp
[[lathe::inspector]]
void fence_inspector ( lathe::pane& at, const fence& what ) {

	at.field ( "posts" );
	at.field ( "gap" );
	at.quiet ( "{} m long", what.gap * ( what.posts - 1 ) );
	at.begin_row ( );

	if ( at.button ( "Tight" ) )
		at.set ( "gap", 0.5f );

	if ( at.button ( "Wide" ) )
		at.set ( "gap", 3.0f );

	at.end_row ( );

	if ( what.posts > 200 )
		at.warning ( "A fence has at most 200 posts" );

}
```

`field` draws the usual row of a field, with its tip, its range and its undo, and `fields` draws all of them; a field that is left out is not shown. `set` changes a field, once for each picture drawn. `owner` is the entity's id. Everything else works as in a window. With several entities selected, the usual rows show. Fields that people [pinned](editor.md#pinning-fields) stay at the top.

## Tools of your own in the scene view

A function with the `tool` attribute becomes a tool for the scene view: it knows where the pointer is in the scene, draws there and acts on clicks.

```cpp
[[lathe::tool ( "Place posts", tip ( "Puts a post where you click" ), menu ( "Level" ), keys ( "Ctrl+Alt+P" ) )]]
void place_posts ( lathe::aim& at ) {

	double& radius = at.share ( "post radius", 1.0 );

	if ( !at.over )
		return;

	at.ring ( at.point, at.normal, static_cast < float > ( radius ), { 1.0f, 0.8f, 0.2f, 1.0f } );
	at.words ( at.point, "{} m", radius );

	if ( at.pressed )
		at.run ( "place_post x={} y={} z={} radius={}", at.point.x, at.point.y, at.point.z, radius );

}
```

Here `place_post` is an [action](#actions-of-your-own) of the same game that makes the post. The title, `tip`, `menu` and `keys` are those of an action, and so is its name: `place_posts` in the Console, the finder, a shortcut or the [tool bar](editor.md#the-tool-bar) takes the tool up, and again puts it down. Escape puts it down too, and so do Measure and playing.

The function runs for every picture while the tool is held. The left button is then the tool's; the camera moves as always. `point` lies on what is under the pointer, or on the grid when nothing is, and `on` is the entity there. In a 2D scene `flat` is set, `point` has no depth and `on` is 0. `pressed`, `held` and `released` follow the left button. What is drawn lasts one picture.

`run` waits until the picture is drawn, and each is an undo step, so for a stroke gather the points and run one action on `released`. A number under `share` is the same in the tools, [windows](#windows-of-your-own-in-the-editor) and inspectors of the game, so a window can hold a tool's settings.

## Placing patterns while the game runs

`commands::place` puts a copy of a [pattern](editor.md#patterns) into the running world, with everything under it, and gives back its top entity:

```cpp
[[lathe::system ( tick )]]
void drop ( lathe::query < const lathe::position&, const crane& > cranes, lathe::commands make ) {

	for ( auto [ at, one ] : cranes ) {

		lathe::entity crate = make.place ( "patterns/crate.pattern", at.value );

		make.add ( crate, falling { one.pull } );

	}

}
```

The name is the file's place in the game's folder. A place, a place and a turn (`vector3d`, `quaternion`), or a place and an angle in 2D (`vector2d`, `float`) go to the top entity; without one the copy stands where the pattern was saved. The copy is made with the system's other commands, so later commands of the same system can already change the entity, and the same tick makes the same entities in every run, replay and predicted tick. A copy made this way is ordinary entities: it is not tied to its file.

Patterns are read when the game starts, and those of a part when the part arrives, so placing one opens no file. A name no pattern has places nothing and is reported in the log with the system that asked. Shipping packs every pattern in the game's folder and the files they name.

## A scene inside a scene

A scene [placed inside another](editor.md#a-scene-inside-a-scene) in the editor is part of it: its entities load with the outer scene, and every system finds them as it finds the rest. The entity above them has a `lathe::nested_scene`, whose `file` is the inner scene. Moving, turning, turning off or destroying that entity does it to the whole inner scene, and it can carry components of the game's own:

```cpp
struct [[lathe::component]] sinking {

	float speed = 0.5f;

};

[[lathe::system ( tick )]]
void sink ( lathe::query < const lathe::nested_scene&, const sinking&, lathe::position& > rooms, const lathe::tick& now ) {

	for ( auto [ room, how, at ] : rooms )
		at.value.y -= how.speed * static_cast < float > ( now.step );

}
```

- The inner scene does not count as open, so [code for one scene](#code-for-one-scene) does not run for it.
- Its `scene_physics` does not count either; the outer scene's does.
- `commands::place` takes patterns only. To bring in a scene while the game runs, use [`add_scene`](#opening-scenes-beside-each-other).

## Going to another scene

`commands::open_scene` ends the open scene and opens another in its place, in the middle of a tick and in the same world:

```cpp
[[lathe::system ( tick )]]
void leave ( lathe::query < const door& > doors, lathe::commands make ) {

	for ( auto [ one ] : doors )
		if ( one.reached )
			make.open_scene ( "scenes/cave.scene" );

}
```

- An entity with the `stays` component comes along, with everything below it. Give it to the player in the Inspector, or with `make.add < lathe::stays > ( who )`. One that stays under one that leaves is let go where it stood.
- Everything else goes, also what the game made while it ran. Links to those entities no longer find anything.
- Resources, such as a score or the tick's number, are kept.
- An entity that stayed is not made a second time when a scene that holds it opens again. A player saved in the first level is there once, however often the game comes back, and what it lost on the way stays lost.

The change is made with the system's other commands: those after it already work in the new scene. The same tick opens the same scene in every run and replay, and rewinding goes back across it. The scene's text is read when the game starts, so opening it does not wait for the disk; its pictures and models load as they are first needed, or beforehand with [`files.load`](#loading-files-ahead).

In an online game the server decides, and every player goes along: see [Changing the scene of an online game](networking.md#changing-the-scene-of-an-online-game).

`open_scene` returns false when no scene has that name, and on a client of an online game, which waits for the server. A scene that does not read leaves the world as it is. A missing or unreadable scene is reported in the log. Playing in the editor uses the open scene as it is now, saved or not. Shipping packs every scene in the game's folder and the files they name.

## Opening scenes beside each other

`commands::add_scene` opens a scene without closing the one that is open. A large level can be split into scenes that come and go as the player walks through it:

```cpp
[[lathe::system ( tick )]]
void come_near ( lathe::query < const gate& > gates, lathe::commands make ) {

	for ( auto [ one ] : gates ) {

		if ( one.near )
			make.add_scene ( one.scene.get ( ), 100 );
		else
			make.drop_scene ( one.scene.get ( ) );

	}

}
```

- The second value is how many entities are placed per tick, 200 unless given. A smaller number spreads the work over more ticks, and 0 places the whole scene in the next one.
- What has been placed stays switched off until the scene is complete. Then all of it is switched on in the same tick, so no system ever sees half a scene.
- `look_scene` tells how far a scene is: `scene_state::SHUT`, `COMING` or `OPEN`.
- `drop_scene` removes the scene's entities, also when it is still coming. Those with `stays` are kept, and so is anything from elsewhere that was put under one of them. What the game made while it ran belongs to no scene and is kept too, unless it hangs below an entity that goes.
- An entity that is already in the world from another scene is not made a second time.
- Up to 32 scenes can be open beside the first. `open_scene` closes all of them.

`add_scene` returns false when the scene is open or coming already, and `drop_scene` when it is not, so both can be called every tick as above. Loading counts ticks and not seconds, so every run and replay gets the scene in the same tick. A saved game or a rewind from the middle of loading goes on from there.

The scene's text is read in one go when loading starts; placing its entities is what is spread out. Pictures and models load as they are first needed, or beforehand with [`files.load`](#loading-files-ahead).

While the game plays in the editor, the Hierarchy lists each open scene under its own bar, with the number of entities in it. A scene that is still being placed says Coming, and its rows are gray:

![A market opened beside a plaza while the game plays](../media/scenes-beside.png)

In an online game the server decides here as well: see [Changing the scene of an online game](networking.md#changing-the-scene-of-an-online-game).

### Scenes that open by distance

A `scene_region` does this without code. It is a box in the first scene that names another scene, and the engine opens that scene beside the first when somebody comes near and drops it when all have left:

| Field | Default | Meaning |
| --- | --- | --- |
| `scene` | none | the scene file |
| `size` | 64 64 64 | the box, in units. It stands straight in the world with the entity in its middle, whatever the entity's turn and scale. On an entity with `position_2d` only x and y count |
| `ahead` | 32 | the scene opens when a visitor is this many units from the box |
| `slack` | 16 | it closes when every visitor is this many units farther away than `ahead`, so walking along the edge does not open and close it again and again |
| `pace` | 100 | how many entities are placed per tick; 0 places all of them at once |

- Visitors are the entities with the tag `scene_visitor`. When there are none, every 2D and 3D camera is one. Give the tag to the player, so that a camera flying ahead or a map camera does not open anything.
- One region begins to open per tick, the nearest first. With 32 scenes open, the rest wait.
- The scene's entities stand where its file has them; the region's own place does not move them.
- What happened in a scene is forgotten when it closes. Keep what must last in a resource, or give the entity `stays`.
- A scene that the game opened with `add_scene` is not closed by a region. When a region's entity is destroyed or turned off, the scene it opened closes.
- In an online game the server decides, by the visitors in its world, and every player goes along.
- A scene that is missing or does not read is reported in the log once.

The editor makes regions from a finished level: see [Scenes that open by distance](editor.md#scenes-that-open-by-distance).

### Code for one scene

`scene` in the mark of a system limits it to one scene:

```cpp
[[lathe::system ( tick, scene ( "scenes/shop.scene" ) )]]
void serve ( lathe::query < customer& > customers, lathe::commands make ) {

	for ( auto [ one ] : customers )
		one.waited++;

}
```

- The system runs only while that scene is open, as the first one or beside it. It waits while the scene is still coming.
- Its queries give only the entities of that scene, and `find` says no for any other. The same customers in another scene are left alone.
- What it makes with `create` or `place` belongs to the scene, so `drop_scene` takes it along.
- The path is the one `open_scene` and `add_scene` take. A system names one scene or none; without `scene` it runs in all of them.

[System Order](simulation.md) shows the scene at the end of the system's row. While the game plays, the row is gray until the scene is open.

## Vectors and quaternions

`vector2`, `vector3`, `vector4`, the double `vector2d` and `vector3d`, and `quaternion` have operators and methods. A step along a direction, for example, is:

```cpp
lathe::vector3 way = ( target.value - at.value ).single ( );
float step = static_cast < float > ( now.step );

if ( way.length_2d ( ) > 1.0f )
	at.value += way.normalized ( ) * speed * step;

turn.value = turn.value.toward ( lathe::quaternion_facing ( way ), 3.0f * step );
```

| Method | Result |
| --- | --- |
| `length ( )`, `length_squared ( )` | The length, or its square, which is faster to compare |
| `length_2d ( )`, `distance_2d ( to )` | The same on the ground, without the height `y`, for 3D vectors |
| `distance ( to )`, `distance_squared ( to )` | How far apart two places are |
| `dot ( other )`, `cross ( other )` | The dot and cross product; in 2D the cross product is one number |
| `normalized ( )` | The same direction with length 1, or zero for a zero vector |
| `limited ( most )` | No longer than `most` |
| `lerp ( to, amount )`, `toward ( to, step )` | A blend, and a move by at most `step` |
| `reflect ( normal )`, `project ( onto )` | A bounce off a surface, and the part along another vector |
| `smallest ( other )`, `largest ( other )` | The smaller or larger of each part |
| `near ( other, within )` | Whether two places are at most `within` apart |
| `angle ( other )` | The angle between two in radians; for `vector2` it has a sign, and `angle ( )` is its own direction |
| `rotated ( turn )`, `perpendicular ( )` | A `vector2` turned to the left by an angle, or by a quarter |
| `single ( )` | A double vector as floats |

A quaternion turns a vector with `turn * vector` and combines with `second * first`. It also has `normalized`, `conjugate`, `inverse`, `dot`, `length`, `angle`, `slerp`, `toward`, and `right`, `up` and `forward`, which is -z. `quaternion_around ( axis, turn )`, `quaternion_between ( from, to )` and `quaternion_facing ( forward, up )` make one.

## Saving the game

A frame system can take a `lathe::saves` parameter to save the whole game and to go back to it, for a menu, a checkpoint or a quick save:

```cpp
[[lathe::system ( frame )]]
void menu ( lathe::saves kept, pause_menu& page ) {

	if ( page.save )
		kept.keep ( "slot-1", "Before the door" );

	if ( page.load && kept.has ( "slot-1" ) )
		kept.open ( "slot-1" );

	for ( int32_t i = 0; i < kept.count ( ); i++ )
		page.show ( i, kept.look ( i ) );

}
```

| Call | What it does |
| --- | --- |
| `keep ( slot, title )` | Saves the game in a slot, over what was there |
| `open ( slot )` | Goes on from a save |
| `drop ( slot )` | Deletes a save |
| `restore ( slot )` | Brings back the save deleted last from that slot, unless there is a new one in it |
| `has ( slot )` | Whether the slot holds a save |
| `count ( )`, `look ( i )` | The saves, newest first: slot, title, time in seconds since 1970, tick and size, and `problem` when a file is damaged |

- A save holds every entity, component and resource, so the ticks after loading come out as they would have without it. A field marked `[[lathe::saved ( off )]]` starts afresh instead, for what should not outlive a session, such as a menu that was open.
- A variable outside every type, and a static member of a component or resource, is not part of the world, so saves and rewinding leave it out. The build warns about each in the Error List. Keep it in a resource instead, or mark it `[[lathe::saved ( off )]]` when it is meant to be left out. Constants are not warned about.
- What is asked happens between ticks, in the order it was asked, also while the game is paused. `keep` and `open` return false at once when the slot's name is not made of small letters, digits, `-` and `_`, when a save is missing or damaged, and while a recording is watched.
- A tick system cannot save. Let it set a field or send an event that a frame system reads, as for a checkpoint.
- A file is written beside the old one and then takes its place, so a crash or a full disk leaves the old save as it was. A damaged file is never loaded, and the running game goes on.
- Components and resources that changed since the save are brought over by the rules [below](#types-that-change).
- Loading ends a recording, and the editor can rewind back to the load but not across it.

![A pier at sunset with a panel of three saved games, each with its title, its tick and buttons to open and delete it](../media/saved-games.png)

A shipped game keeps its saves in the user's own settings folder under the game's name, or in the folder given with `--saves`. Playing in the editor keeps them in `.lathe/saves` in the game's folder, apart from those of the shipped game.

## What the player chose

Volume, mouse speed or the name a player goes by belong to the player, not to one saved game. A frame system can take a `lathe::choices` parameter to keep them between sessions:

```cpp
[[lathe::system ( frame )]]
void options ( lathe::choices kept, options_page& page ) {

	if ( !page.read ) {

		page.volume = kept.number ( "volume", 0.8f );
		page.invert = kept.on ( "invert-look", false );
		page.read = true;

	}

	if ( page.changed ) {

		kept.set_number ( "volume", page.volume );
		kept.turn ( "invert-look", page.invert );
		page.changed = false;

	}

}
```

![An options page in its third session: the volume, the unticked box and the day are as the player left them](../media/player-choices.png)

| Call | What it does |
| --- | --- |
| `number ( name, fallback )`, `whole ( name, fallback )` | The number kept under a name |
| `on ( name, fallback )` | Whether a switch is on |
| `words ( name, fallback )` | A text, good until the next change |
| `set_number`, `set_whole`, `turn`, `set_words` | Keep a value under a name |
| `has ( name )`, `drop ( name )` | Whether there is one, and forgetting it |

- The fallback comes back when nothing is kept under the name, or when what is kept is of another kind.
- A name has up to 64 small letters, digits, `-`, `_` and `.`; a text up to 4,096 bytes; a game keeps up to 1,024 choices. A call that keeps something returns false when it cannot.
- Loading a saved game or changing the scene leaves the choices as they are.
- Only frame systems take them. What a tick does must not depend on one player's choices, or two computers would play different games.
- They are written a second after a change and when the game ends, so a slider can keep its value in every frame.
- Playing in the editor with several players, the first one's choices are kept and the others' last until play stops.

A shipped game writes them to `choices.lines` in the user's own settings folder under the game's name, or in the folder given with `--saves`; it is a text file that can be read and edited. Playing in the editor uses `.lathe/choices.lines` in the game's folder.

## Awards and best results

`lathe::awards` and `lathe::board` keep what a player has won and the best results on this computer. Both are made from the `lathe::choices` of a frame system and are kept in the same file, apart from saved games.

```cpp
constexpr lathe::award game_awards [ ] = {

	{ .name = "first-win", .title = "First win", .about = "Win a race" },
	{ .name = "rich", .title = "Rich", .about = "Hold 10,000 coins", .goal = 10000.0f },
	{ .name = "night-owl", .title = "Night owl", .about = "Race after midnight", .secret = true }

};

[[lathe::system ( frame )]]
void award_players ( lathe::choices kept, const race& now, award_page& page ) {

	lathe::awards awards = { kept };

	if ( now.finished && awards.give ( game_awards [ 0 ] ) )
		page.show = 0;

	if ( awards.reach ( game_awards [ 1 ], now.coins ) )
		page.show = 1;

	if ( now.finished && !page.kept ) {

		page.place = lathe::board { .kept = kept, .name = "harbor", .lowest = true }.add ( now.seconds, "Robin" );
		page.kept = true;

	}

}
```

| Call | What it does |
| --- | --- |
| `reach ( award, value )` | Keeps the value if it is the most so far. True once, the moment it gets to the award's `goal` |
| `add ( award, amount )` | Adds to it, such as one more crate broken |
| `give ( award )` | Wins it at once |
| `has`, `reached`, `share`, `won ( list )` | What the player has, how far it is, the same from 0 to 1, and how many of a list are won |
| `board.add ( value, who )` | Puts a result in its place and gives the place from 0, or -1 when it is not among the best |
| `board.count ( )`, `row ( place )` | The results, each with `value` and `who` |

- `reach` with a number the game keeps anyway is the safest. In an online game a tick can run twice, and an `add` for something a tick did would then count twice.
- The names of awards and boards are part of what is kept: change titles freely, names never. They have up to 48 letters.
- The file belongs to the player and can be edited, so nothing here proves a result to anybody else.
- A store's own awards, such as Steam's, need the store's library, which Lathe does not hold. Keep the list here and, each time the game starts and each time a call returns true, hand every award that `has` says is won to the store; giving one twice does no harm there. For a list of results shared by everybody, send them to a server of your own with [`lathe::web`](networking.md#asking-a-web-server).

## Taking photos

A frame system can take a `lathe::photos` parameter to take pictures of the game, for a photo mode, a share button or the picture beside a saved game:

```cpp
[[lathe::system ( frame )]]
void camera_button ( lathe::photos camera, lathe::ui ui, photo_page& page ) {

	if ( page.pressed )
		camera.take ( );

	if ( page.poster )
		camera.take ( "poster", 7680, 4320 );

	if ( camera.look ( ).drawing )
		return;

	page.show ( ui, camera.look ( ).file );

}
```

| Call | What it does |
| --- | --- |
| `take ( name, width, height )` | Takes a photo of the next frame. Without a name the photos are numbered, `photo-1`, `photo-2` and so on; a name that was used before is written over. Without a size it is as large as the window |
| `look ( )` | `file`, the last photo written; `problem`, why the last one could not be taken; `taken` and `waiting`, how many are written and still to come; and `drawing` |

- `drawing` is true in the frame that is drawn for a photo. Leave the interface out in that frame, as above, and the photo shows only the game.
- A photo as large as the window is a copy of the frame the player sees. It is read back when the graphics card is done with it and written on another thread, so play goes on.
- One with a size of its own is drawn again at that size, 16 to 8,192 pixels a side, with everything loaded and settled first. The game stands still while it is drawn, a second or more for a large one.
- On a high dynamic range screen every photo is drawn again, in the normal range.
- `take` returns false when the name is not made of small letters, digits, `-` and `_`, when a size is out of range, and when 16 photos are waiting.
- The files are PNG.

A shipped game keeps its photos in `photos` in the user's own settings folder under the game's name, or in the folder given with `--photos`. Playing in the editor keeps them in `.lathe/photos` in the game's folder; there a photo without a size is 1920 by 1080.

## Types that change
A component or resource can change after scenes were saved with it. What needs nothing, and what needs a word in the 
code:

| Change | What happens to what was saved |
| --- | --- |
| A field is added | It takes the value the code gives it |
| A field becomes another kind of number | The number is converted: rounded for a whole number, held to what the new kind can hold |
| An array gets shorter or longer | The values that fit are kept, new places take the code's value |
| The items of a list or the entries of a map change | Each one is brought over by the same rules as a field. When two keys of a map become the same number, the first one stays |
| A field gets a new name | Write the old one: `[[lathe::was ( speed )]] float pace = 4;` |
| A type gets a new name | Write the old one: `struct [[lathe::component, lathe::was ( mover )]] walker` |
| A field or a type is removed | Its values stay in the scene and are kept aside until the code has it again or someone drops them ([editor.md](editor.md#values-without-code)) |
| A field means something else, or two become one | Give the type a version and write an upgrade |

A type starts at version 1. `lathe::version` says it has moved on, and a function marked `[[lathe::upgrade]]` brings 
what was saved by an earlier one up to date:

```
struct [[lathe::component, lathe::version ( 2 )]] weapon {

	float delay = 0.25f;

};

[[lathe::upgrade]]
void weapon_upgrade ( const lathe::older& from, weapon& now ) {

	if ( from.version < 2 )
		now.delay = static_cast < float > ( from.number ( "delay_ms", 250 ) / 1000 );

}
```

The function runs once for each saved value of an earlier version, after the fields that still fit are filled in. 
`from.version` is the version it was saved with, `from.has ( "name" )` tells whether it had a field, `from.number ( 
"name", otherwise, place )` reads a number from it and `from.truth ( "name" )` a yes or no. A record is brought 
up to date by the upgrade of its own type. A type has one upgrade, which has to handle every earlier version. It runs when a scene is 
opened, when a shipped game reads its scenes and when code is swapped while the game runs. The scene is saved in the new 
form with its next change, and is not upgraded again.

The scene file holds the version of each type past its first in a line such as `shape game::weapon 2`. A record inside a 
component also has its fields listed there, `shape game::stats 1 health 1 armor 1`, so that its values find their fields 
by name after some are added, removed or moved. Leave those lines as they are when editing a scene by hand. A scene 
without them is read as version 1.

## Registering a module

A module exports one function, `int32_t lathe_module ( lathe::registry* into )`. It registers its types with `into->calls->type_add` (name, size, alignment, role, clock, fields with offsets taken by `__builtin_offsetof`, and the struct's own default values), finds the engine's types with `type_find`, and adds each system with `system_add`: its name, phase, the function that builds its parameters and calls it, what it reads and writes, its order constraints and its queries. `lathe::id_of < type > ( )` gives a registered type's id; a module defines it for each type it uses. The reflection generator writes all of this from the attributes in game code, and `lathe build` compiles it with the module ([build.md](build.md#building-a-module)).

## The engine side

`code::module_host` (`src/code/loader/host`) fills the `engine` table for a world and a schedule. `module_register ( host, entry, why )` calls a module's registration function. Types become world type records; a type registered again with the same layout keeps its id, and with another layout is refused. Each system becomes a schedule system whose run builds a `lathe::context` over the world's system context, so its queries walk the world's chunks, its commands go into its own command list in schedule order, and its resources and events are the world's.

## Declaring a built-in component

A component the engine provides is declared once:

1. The struct, with its defaults, in the file of its topic under `sdk/lathe` (or `src/world/layouts/own/own.h` when games do not see it). Where the compiler would leave a gap, name it with a `spare` member that starts at zero, so no byte holds what happened to be on the stack.
2. One row for each member in its family's header under `src/world/layouts`, in the members' order: `ROWS_FIELD ( lathe::sound_3d, pitch, .least = 0.05, .most = 8.0, .tip = "Playback speed; 2 is an octave up" )`. After the member come only the marks it needs: `.names` for the choices of an enum, `.color`, `.asset`, `.replicate`, `.step` for the precision it is sent with, `.least` and `.most` for limits the engine keeps, `.tip` for the inspector, `.shown_for` for a field that matters only for some values of the first one (one bit a value), and `.spare` for a member that only fills space.
3. An id in `type_registry` (`src/world/types/types.h`) and a line in `src/world/layouts/listing/listing.cpp`, at the end, since the order gives the types their ids.

The world's type registry and the code generator's model are both built from these rows. Offsets, sizes, kinds and defaults come from the struct itself. A member with no row, rows out of order, an enum value with no word or a struct that would be stored at another size does not compile, and the error names the type. The `layouts_` tests compare the registry and the model with the rows and name the component that differs.

Engine systems read and write whole components with `cells_read`, `cells_edit` and `cells_put` (`src/world/cells`), never by byte offset; `src/animation/bones` is a short example.

## Output

`code::module_output` on the host is where a module's drawing and sounds go: functions for shapes, lines, text, transforms and sounds, and a pointer handed back to each. The game points it at its canvas and mixer; tests point it at a recorder. It survives every live swap. A draw system's calls arrive in the order it made them.

## Loading a module

`code::load_module ( built, serial, loaded, why )` (`src/code/loader/load`) copies a built library to `<name>.loaded-<serial>.dll` beside it and loads the copy, so the build can write the library again while the game runs, and finds `lathe_module`. `load_release` unloads the copy and removes it. A module's systems must leave the schedule before its library is let go.