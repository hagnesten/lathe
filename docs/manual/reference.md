# Reference

Every name in `lathe::`, by the header it is in. `#include "lathe/lathe.h"` brings them all. [The SDK](scripting.md) shows how they are used together.

- [aims.h](#aimsh)
- [animation.h](#animationh)
- [assets.h](#assetsh)
- [attacks.h](#attacksh)
- [awards.h](#awardsh)
- [bags.h](#bagsh)
- [basics.h](#basicsh)
- [building.h](#buildingh)
- [cameras.h](#camerash)
- [chance.h](#chanceh)
- [checking.h](#checkingh)
- [controls.h](#controlsh)
- [cutscenes.h](#cutscenesh)
- [desk.h](#deskh)
- [devices.h](#devicesh)
- [drawing.h](#drawingh)
- [earth.h](#earthh)
- [graphics.h](#graphicsh)
- [importing.h](#importingh)
- [input.h](#inputh)
- [interface.h](#interfaceh)
- [keeping.h](#keepingh)
- [links.h](#linksh)
- [loading.h](#loadingh)
- [logging.h](#loggingh)
- [math.h](#mathh)
- [navigation.h](#navigationh)
- [network.h](#networkh)
- [online.h](#onlineh)
- [panes.h](#panesh)
- [physics.h](#physicsh)
- [placement.h](#placementh)
- [powers.h](#powersh)
- [quests.h](#questsh)
- [rays.h](#raysh)
- [report.h](#reporth)
- [rotations.h](#rotationsh)
- [saves.h](#savesh)
- [sketching.h](#sketchingh)
- [sound.h](#soundh)
- [sounds.h](#soundsh)
- [storage.h](#storageh)
- [talks.h](#talksh)
- [testing.h](#testingh)
- [ui.h](#uih)
- [vectors.h](#vectorsh)
- [water.h](#waterh)
- [ways.h](#waysh)
- [world.h](#worldh)

## aims.h

### aim

What a scene tool of your own gets for every picture drawn while it is held: where the pointer is in the scene, and what to draw there

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `over` | `bool` | `false` | Whether the pointer is over a place in the scene; the point means nothing when it is not |
| `flat` | `bool` | `false` | Whether the scene view shows the scene in 2D |
| `pressed` | `bool` | `false` | Yes in the picture the left button goes down over the scene |
| `held` | `bool` | `false` | Yes while the left button that went down over the scene is held |
| `released` | `bool` | `false` | Yes in the picture that button is let go |
| `shift` | `bool` | `false` | Whether Shift is down |
| `control` | `bool` | `false` | Whether Ctrl is down |
| `on` | `uint64_t` | `0` | The id of the entity under the pointer; 0 over the ground or nothing |
| `point` | `vector3d` |  | The place under the pointer: on the entity there, or on the grid |
| `normal` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | The way the surface under the pointer faces |

| Method | What it does |
| --- | --- |
| `void line ( const vector3d& from, const vector3d& to, const vector4& ink )` | Draws a line in the scene view, for this picture |
| `void ring ( const vector3d& middle, const vector3& around, float radius, const vector4& ink )` | Draws a circle around a place in the scene view, for this picture |
| `void words ( const vector3d& at, const char* said, const kinds&  )` | Writes words beside a place in the scene view, for this picture |
| `void say ( const char* said, const kinds&  )` | Shows words in the status bar |
| `void run ( const char* command, const kinds&  )` | Runs a command of the editor once the picture is drawn, with a value for each `{}`. Each is an undo step |
| `const char* answer ( )` | What the last command this tool ran gave back |
| `double& keep ( const char* key, double fallback )` | A number the editor keeps for this tool under a name |
| `double& share ( const char* key, double fallback )` | A number under a name that every window, inspector and scene tool of the game shares |
| `int32_t selected_count ( )` | How many entities are selected |
| `uint64_t selected ( int32_t index )` | The id of a selected entity, by its place in the selection; 0 when there is none |

## animation.h

### model_3d

A model from a file

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `path` | `text` |  | The model file |

### animation_3d

Plays one clip of a model. For fades and graphs use `animator_3d`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `clip` | `text` |  | The clip that plays, by its name in the model |
| `time` | `float` | `0.0f` | Where the clip is, in seconds |
| `speed` | `float` | `1.0f` | 2 plays twice as fast |
| `start` | `float` | `0.0f` | Seconds added to `time`, so that several do not move alike |
| `loop` | `bool` | `true` | Whether it starts over at its end |
| `playing` | `bool` | `true` | Whether it plays |

### bone_2d

A bone of a 2D character

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `length` | `float` | `1.0f` | Its length |
| `rest_position` | `vector2` |  | Where it is in the resting pose |
| `rest_angle` | `float` | `0.0f` | How it is turned in the resting pose, in radians |
| `rest_scale` | `vector2` | `{ 1.0f , 1.0f }` | Its size in the resting pose |

### skin_2d

Bends a sprite with its bones

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `bones` | `entity [ 8 ]` |  | The bones that bend the picture |
| `weights` | `buffer < uint8_t >` |  | How much each bone moves each point |
| `binds` | `buffer < uint8_t >` |  | Where each bone was when the picture was fastened to it |
| `columns` | `uint32_t` | `1` | How many columns of points the picture has |
| `rows` | `uint32_t` | `1` | How many rows of points the picture has |
| `mesh` | `buffer < uint8_t >` |  | The picture's own points and triangles, drawn around it or placed by hand; the columns and rows are used while it is empty |

### morph_2d

Mixes drawn shapes into a sprite, such as a smile

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `amount` | `float` | `1.0f` | How much of all the shapes is used (0.0 to 1.0) |

| Method | What it does |
| --- | --- |
| `bool set ( const char* name, float value )` | Sets how far a shape is mixed in, by its name |
| `float get ( const char* name, float fallback )` | How far a shape is mixed in |
| `void clear ( const char* name )` | Goes back to no shapes |

### ik_2d_kind

How an `ik_2d` bends its bones

| Value | What it does |
| --- | --- |
| `IK_2D_TWO_BONE` | Two bones, as an arm or a leg |
| `IK_2D_CCD` | A chain of any length, as a tail |

### ik_2d

Bends 2D bones so that the last one reaches a target

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `entity` |  | The entity whose place the tip reaches for |
| `kind` | `uint32_t` | `IK_2D_TWO_BONE` | Two bone bends like an arm or a leg, ccd turns a chain of bones one at a time |
| `chain` | `uint32_t` | `2` | For ccd, how many bones from this one up take part (1.0 to 16.0) |
| `iterations` | `uint32_t` | `10` | For ccd, the most rounds over the chain (0.0 to 64.0) |
| `weight` | `float` | `1.0f` | How much of the solution is used (0.0 to 1.0) |
| `order` | `int32_t` | `0` | Lower orders are solved first |
| `flip` | `bool` | `false` | Which side a two-bone limb bends to |

### clip_2d

A 2D animation, made in the editor

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `length` | `float` | `1.0f` | How long it is, in seconds |
| `rate` | `float` | `30.0f` | Frames a second, which keys made in the editor snap to |
| `loop` | `bool` | `true` | Whether it starts over at its end |

### animator_2d

Plays `clip_2d` animations and fades between them

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `clip` | `entity` |  | The clip that plays |
| `next` | `entity` |  | The clip it fades to |
| `time` | `float` | `0.0f` | The second the clip is at |
| `speed` | `float` | `1.0f` | How fast it plays |
| `next_time` | `float` | `0.0f` | The second the next clip is at |
| `fade` | `float` | `0.25f` | How long the fade takes, in seconds |
| `faded` | `float` | `0.0f` | How much of the fade is done, in seconds |
| `playing` | `bool` | `true` | Whether it plays |

### animation_event_2d

The event of a mark in a 2D clip that is passed

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The entity that plays the clip |
| `clip` | `entity` |  | The clip |
| `key` | `uint32_t` | `0` | The mark's name as a number, to compare with `event_key` |
| `time` | `float` | `0.0f` | The second of the mark |

### animator_3d

Plays the clips of a model, fades between them and follows an animation graph

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `machine` | `text` |  | A state machine file that picks the clips; empty plays the clip below |
| `clip` | `text` |  | The clip that plays |
| `next` | `text` |  | The clip it fades to |
| `time` | `float` | `0.0f` | The second the clip is at |
| `speed` | `float` | `1.0f` | How fast it plays |
| `next_time` | `float` | `0.0f` | The second the next clip is at |
| `fade` | `float` | `0.25f` | How long the fade takes, in seconds |
| `faded` | `float` | `0.0f` | How much of the fade is done, in seconds |
| `loop` | `bool` | `true` | Whether the clip starts over at its end |
| `playing` | `bool` | `true` | Whether it plays |
| `root_motion` | `bool` | `false` | Whether the clip moves the entity along |

| Method | What it does |
| --- | --- |
| `void set ( const char* name, float value )` | Sets a value of its animation graph, by its name |
| `float get ( const char* name, float fallback )` | A value of its animation graph |
| `void fire ( const char* name )` | Sets off a trigger of its animation graph |

### gesture_3d

Plays a gesture over a character's animation, such as a reload or a wave

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `gesture` | `uint32_t` | `0` | The gesture of the character's state machine that plays |
| `section` | `uint32_t` | `0` | The section it starts from |
| `next` | `uint32_t` | `0` | The section that follows the one playing, once |
| `speed` | `float` | `1.0f` | 2 plays twice as fast |
| `start` | `bool` | `true` | Starts it on the next tick |
| `weight` | `float` | `0.0f` | How far in it is, from 0 to 1 |
| `time` | `float` | `0.0f` | Where it is in its clip, in seconds |

| Method | What it does |
| --- | --- |
| `void play ( const char* name, const char* from )` | Plays a gesture over the animation, by its name |
| `void then ( const char* name )` | Which section follows the one that plays |
| `void stop ( )` | Fades the gesture out |
| `bool is_playing ( )` | Whether a gesture plays |

### arrive_3d_turn

How an `arrive_3d` turns the character

| Value | What it does |
| --- | --- |
| `ARRIVE_3D_KEEP` | Not at all |
| `ARRIVE_3D_FACE` | To face the target |
| `ARRIVE_3D_MATCH` | The way the target is turned |

### arrive_3d

Brings a character to a place just as a gesture needs it there

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `entity` |  | The entity a gesture brings the character to; with none, the place is in the world |
| `place` | `vector3` |  | Where to arrive, in the target's space |
| `gap` | `float` | `0.0f` | Meters it stops short of the place |
| `turn` | `uint32_t` | `ARRIVE_3D_FACE` | Keep its direction, face the place, or match the target's direction |
| `active` | `bool` | `true` | Off, gestures move the character as their clips do |
| `move` | `bool` | `true` | Off, it only turns |

### stepped_3d

Moves a character in steps, as drawn animation does

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `rate` | `float` | `12.0f` | New poses a second: 12 is on twos and 8 on threes of a 24 frame film; 0 moves smoothly (0.0 to 240.0) |
| `start` | `float` | `0.0f` | Seconds that set this one's steps apart from the others' |
| `materials` | `text` |  | Only the surfaces with these materials of the model are held, by name with ; between them; empty holds all of it |

### morph_3d

Mixes the shapes of a model, such as those of a face

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `amount` | `float` | `1.0f` | How much of the weights set here is used over the clips' own (0.0 to 1.0) |

| Method | What it does |
| --- | --- |
| `bool set ( const char* name, float value )` | Sets how far a shape of the model is mixed in, by its name |
| `float get ( const char* name, float fallback )` | How far a shape is mixed in |
| `void clear ( const char* name )` | Goes back to no shapes |

### animation_event_3d

The event of a mark in a 3D clip that is passed, such as a footstep

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The entity that plays the clip |
| `clip` | `uint32_t` | `0` | The clip |
| `key` | `uint32_t` | `0` | The mark's name as a number, to compare with `event_key` |
| `time` | `float` | `0.0f` | The second of the mark |

### ik_3d_kind

What an `ik_3d` does

| Value | What it does |
| --- | --- |
| `IK_3D_TWO_BONE` | Brings a hand or a foot to a target |
| `IK_3D_AIM` | Turns a chain of joints so that the last one points at a target, as a gun does |
| `IK_3D_LOOK` | Turns one joint toward a target |
| `IK_3D_BODY` | Reaches a target with the whole body: the spine bends and the knees give |
| `IK_3D_HOLD` | Keeps a joint where the clips have it while the body reaches |

### ik_3d

Bends a character's pose so that a joint reaches or points at a target

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `IK_3D_TWO_BONE` | Two bone bends a limb, aim turns a chain of joints, look turns the joint alone, body reaches with the whole body, hold keeps the joint where the clips have it while the body reaches |
| `joint` | `text` |  | The joint's name in the model |
| `target` | `entity` |  | The entity reached for; with none, the offset is a place in the world |
| `offset` | `vector3` |  | How far from the target it stays |
| `pole` | `vector3` |  | For two bone and body, the way the middle joint bends, in the character's space |
| `axis` | `vector3` | `{ 0.0f , 0.0f , 1.0f }` | For aim and look, the direction in the joint's space that points at the target |
| `weight` | `float` | `1.0f` | How much of the solution is used (0.0 to 1.0) |
| `chain` | `uint32_t` | `1` | For aim, how many joints from this one up share the turn (1.0 to 8.0) |
| `weights` | `float [ 8 ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f }` | For aim, each link's share of the turn, from the joint up (0.0 to 1.0) |
| `limit` | `float` | `0.0f` | For aim and look, the farthest the axis turns, in radians; 0 is no limit. For body, the farthest each joint of the trunk turns; 0 is 0.6, and 0.4 for a shoulder |
| `order` | `int32_t` | `0` | Lower orders are solved first |

### feet_3d

Stands a character's feet on the ground under them

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `left` | `text` |  | The left foot joint's name |
| `right` | `text` |  | The right foot joint's name |
| `height` | `float` | `0.0f` | How far the ankle is above the sole; 0 takes it from the rest pose |
| `above` | `float` | `0.5f` | How far above the ankle the ray to the ground starts, in meters |
| `reach` | `float` | `0.6f` | How far below the ankle the ray to the ground ends, in meters |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the physics layers the feet stand on |
| `weight` | `float` | `1.0f` | How much of the placement is used (0.0 to 1.0) |
| `pole` | `vector3` | `{ 0.0f , 0.0f , 1.0f }` | The way the knees bend, in the character's space |
| `hips` | `bool` | `true` | Lowers the hips when a foot has to reach down |

### pace_budget

The most `joints` that are posed in a tick, for scenes with many characters

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `joints` | `int32_t` | `0` | The most joints to pose in a tick, counted over all characters; the farthest with a pace_3d wait longer to keep to it. 0 is no limit |

### legs_3d

Walks a character's legs without clips

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `feet` | `text` |  | The foot joints' names with commas between; empty finds the ends of the legs that rest on the ground |
| `groups` | `int32_t` | `2` | How many groups of legs take turns: 2 trots, as many as there are legs steps with one at a time (1.0 to 16.0) |
| `stride` | `float` | `0.0f` | How far a foot may be left behind before it steps, in meters; 0 takes it from the length of the legs |
| `lift` | `float` | `0.0f` | How high a foot is lifted in a step, in meters; 0 takes it from the length of the legs |
| `time` | `float` | `0.25f` | Seconds a step takes; a fast mover takes shorter ones |
| `above` | `float` | `0.0f` | How far above a foot the ray to the ground starts, in meters; 0 takes it from the length of the legs |
| `reach` | `float` | `0.0f` | How far below a foot the ray to the ground ends, in meters; 0 takes it from the length of the legs |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the physics layers the feet stand on |
| `ride` | `float` | `1.0f` | How much the body goes up and down with the ground under the feet (0.0 to 1.0) |
| `tilt` | `float` | `1.0f` | How much the body tilts with the ground under the feet (0.0 to 1.0) |
| `settle` | `float` | `0.15f` | Seconds the body takes to follow the feet |
| `weight` | `float` | `1.0f` | How much of the walk is used over the clips (0.0 to 1.0) |
| `pole` | `vector3` |  | The way the knees bend, in the character's space; 0 0 0 bends each as it is modeled |

### tie_3d_kind

What a `tie_3d` does with its bone

| Value | What it does |
| --- | --- |
| `TIE_3D_FOLLOW` | Moves and turns it with another |
| `TIE_3D_POINT` | Points it at another |
| `TIE_3D_TWIST` | Shares the twist of another |

### tie_3d

Ties a joint to another, for twists, straps and pistons

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `TIE_3D_FOLLOW` | Follow carries the joint along with its source, point turns it toward its source, twist passes on a share of its source's twist |
| `order` | `int32_t` | `0` | Lower orders are tied first |
| `joint` | `text` |  | The joint that is tied, by its name in the model |
| `source` | `text` |  | The joint it is tied to: this character's own, or the target's when that is another character |
| `target` | `entity` |  | The entity it is tied to; with none, the source is a joint of this character |
| `offset` | `vector3` |  | How far from the source, in the source's own directions and scale |
| `turned` | `vector3` |  | How far it is turned from where the tie would put it: yaw, pitch and roll in degrees |
| `across` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | How much of the source's place it takes along the character's x, y and z; 0 leaves its own |
| `turn` | `float` | `1.0f` | How much of the turn it takes; below 0 a twist goes the other way |
| `axis` | `vector3` | `{ 0.0f , 0.0f , 1.0f }` | The direction in the joint's space that points at the source, or that it twists about |
| `up` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | The direction in the joint's space kept as upright as it can be; 0 0 0 leaves its roll alone |
| `weight` | `float` | `1.0f` | How much of the tie is used (0.0 to 1.0) |
| `keep` | `bool` | `true` | Keeps the place it has beside a joint of its own character in the rest pose; off puts it on the source |

### rig_3d

The controls of a character's rig

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `rig` | `text` |  | The rig file in the game's folder, such as hero.rig |
| `weight` | `float` | `1.0f` | How much of the rig is used (0.0 to 1.0) |

| Method | What it does |
| --- | --- |
| `bool set ( const char* name, float value )` | Sets a control of the rig, by its name |
| `float get ( const char* name, float fallback )` | A control of the rig |
| `void clear ( const char* name )` | Puts every control back |

### stances_3d

Mixes stances into a character's animation

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `stances` | `text` |  | The stances file in the game's folder, such as hero.stances |
| `weight` | `float` | `1.0f` | How much of all the stances is used (0.0 to 1.0) |

| Method | What it does |
| --- | --- |
| `bool set ( const char* name, float value )` | Sets how much of a stance is mixed in, by its name |
| `float get ( const char* name, float fallback )` | How much of a stance is mixed in |
| `void clear ( const char* name )` | Goes back to no stances |

### wear_3d

What a character wears, and its shapes and colors

| Method | What it does |
| --- | --- |
| `bool wear ( const char* slot, const char* choice )` | Puts on a piece, by the name of its place and of the piece |
| `bool shape ( const char* name, float value )` | Sets a shape of the body, by its name |
| `bool tint ( const char* name, uint32_t color )` | Sets a color, by its name |

### rove_3d

Picks the clip, and the place in it, that best fits how a character stands and where it should go

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `rove` | `text` |  | The rove file in the game's folder, such as hero.rove |
| `wanted` | `vector3` |  | Which way and how fast the character should go, in meters a second in the world |
| `waited` | `float` | `0.0f` | The seconds since the last search |
| `cost` | `float` | `0.0f` | How far the pose it last chose was from what was asked for |

### sway_3d

Lets hair, tails and coats swing behind a character

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `joint` | `text` |  | The topmost joint that sways, with everything below it |
| `pull` | `float` | `3.0f` | How often a second it would swing about its animated place; 0 lets it hang free |
| `damping` | `float` | `0.5f` | How fast the swinging dies down; 1 comes back without swinging past |
| `air` | `float` | `0.1f` | The share of the damping that comes from still air, so it streams out behind a mover (0.0 to 1.0) |
| `gravity` | `float` | `0.0f` | How much of gravity pulls on it |
| `limit` | `float` | `1.0f` | The farthest a joint turns from its animated pose, in radians |
| `weight` | `float` | `1.0f` | How much of the swaying is used (0.0 to 1.0) |
| `order` | `int32_t` | `0` | Lower orders sway first |
| `clear` | `bool` | `true` | Keeps it out of the character's body |

### liquid_3d

A liquid that sloshes in a glass or a bottle

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `fill` | `float` | `0.5f` | How much of the shape's height the liquid reaches (0.0 to 1.0) |
| `sway` | `float` | `1.0f` | How far it leans when it is moved; 0 keeps it level (0.0 to 4.0) |
| `pace` | `float` | `2.0f` | How many times a second it swings; a wide tank is slower than a glass (0.1 to 20.0) |
| `damping` | `float` | `0.15f` | How fast it calms down; honey is near 1 (0.0 to 1.0) |
| `top` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 0.25f }` | The color of its surface seen from above; the opacity says how much of it shows |

### lit_3d

Which light layers light an entity

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `layers` | `uint32_t` | `1` | The light layers this mesh, model, sprite, tile map or particle effect is on; only lights with one of them light it (0.0 to 65535.0) |

### ragdoll_3d

Makes a character go limp, or react to hits

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `active` | `bool` | `false` | Hands the pose to physics |
| `recover` | `float` | `0.5f` | Seconds the pose takes to blend back to the animators |
| `mass` | `float` | `70.0f` | Kilograms shared by the ragdoll's bodies |
| `layer` | `uint32_t` | `31` | The physics layer of the ragdoll's bodies (0.0 to 31.0) |
| `react` | `float` | `5.0f` | How hard hits turn the bones when it is not ragdolled |
| `stiffness` | `float` | `80.0f` | How strongly the bones spring back from a hit |
| `damping` | `float` | `12.0f` | How fast the bones settle after a hit |
| `description` | `text` |  | A ragdoll file; empty makes one from the skeleton |
| `muscle` | `float` | `0.0f` | How strongly the joints keep the animated pose: 0 is limp, 0.2 just holds limbs up, 1 keeps the pose (0.0 to 4.0) |
| `carry` | `float` | `0.0f` | How strongly the hips are held where the animation has them: 0 falls, 1 stands and walks (0.0 to 4.0) |

### hit_3d

Send this event to make a character flinch from a hit

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The character |
| `point` | `vector3` |  | Where it was hit |
| `impulse` | `vector3` |  | How hard and which way, in newton seconds |

## assets.h

### asset_state

How far a file has come, from `assets.state`

| Value | What it does |
| --- | --- |
| `ABSENT` | Not loaded, and nobody asked for it |
| `LOADING` | On its way |
| `READY` | Loaded and ready to use |
| `MISSING` | The game has no such file, or it could not be read |

### part_state

How far a part of the game has come, from `parts.state`

| Value | What it does |
| --- | --- |
| `ABSENT` | Not here, and nobody asked for it |
| `COMING` | Downloading |
| `READY` | Here and ready to use |
| `FAILED` | The download failed; `parts.stop` lets it be tried again |

### asset

A link to a file of the game, such as a picture, model or sound

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `key` | `uint64_t` | `0` | The file's number, the same on every computer; 0 is no file |

| Method | What it does |
| --- | --- |
| `bool valid ( )` | Whether it links to a file at all |

### buffer

A list kept in a component: numbers, values or entities, as many as needed. Read it with `commands.read` or `contents`, and fill it with `commands.fill`

### map_entry

One pair of a `map`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `key` | `kind` | `{ }` | What it is found by |
| `value` | `held` | `{ }` | What is kept under the key |

### map

A list of pairs kept in a component, found by key and always in the order of its keys

### map_before

```cpp
bool map_before ( const kind& a, const kind& b )
bool map_before ( const entity& a, const entity& b )
bool map_before ( const asset& a, const asset& b )
```

Whether one key comes before another in a `map`. Write one for your own type to use it as a key

### row_value

What one field of a row holds

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `number` | `double` | `0.0` | Its number |
| `words` | `const char*` | `""` | Its words, or the name of its choice |
| `file` | `asset` |  | Its file |

## attacks.h

### attack_target

Something an attack hits

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The entity |
| `point` | `vector3` |  | Where it is hit |
| `normal` | `vector3` |  | The way back to the attacker, or out of the surface for a line |
| `distance` | `float` | `0.0f` | How far away it is |
| `score` | `float` | `0.0f` | What `score` gave for it |
| `surface` | `uint32_t` | `0` | What it is made of there |

### attack_targets

```cpp
int32_t attack_targets ( const rays& sight, const attack_rule& rule, vector3 from, quaternion turn, entity by, attack_target* out, int32_t most, const keeper& keep, const scorer& score )
```

Picks what an attack hits in 3D, in order; gives how many. `keep` says for an entity whether it counts, and `score` gives its number for the order

### attack_targets_2d

```cpp
int32_t attack_targets_2d ( const rays& sight, const attack_rule& rule, vector2 from, float angle, entity by, attack_target* out, int32_t most, const keeper& keep, const scorer& score )
```

The same in 2D, with the angle it faces

## awards.h

### award

One award of a game: what earns it and what players see

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `const char*` | `""` | Its name in small letters, digits, `-` and `_`, up to 48 letters; never changed once players have it |
| `title` | `const char*` | `""` | The title players see |
| `about` | `const char*` | `""` | What it is for |
| `goal` | `float` | `1.0f` | How much has to be reached for it |
| `secret` | `bool` | `false` | Whether the game should hide it until it is won |

### board_row

One result of a `board`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `value` | `double` | `0.0` | The number |
| `who` | `const char*` | `""` | Whose it is; good until the next change |

### awards

What this player has won, made from `lathe::choices` in a frame system

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kept` | `choices` |  | The choices it is kept in |

| Method | What it does |
| --- | --- |
| `float reached ( const award& one )` | How far the player has come with an award |
| `float share ( const award& one )` | The same from 0 to 1 |
| `bool has ( const award& one )` | Whether the player has won an award |
| `bool reach ( const award& one, float value )` | Keeps a number if it is the most so far; true the moment that wins the award |
| `bool add ( const award& one, float amount )` | Adds to how far the player has come; true the moment that wins the award |
| `bool give ( const award& one )` | Wins an award at once; true if the player did not have it |
| `void forget ( const award& one )` | Takes an award and how far it had come away |
| `int32_t won ( const award  )` | How many of a list the player has won |

### board

A list of the best results on this computer, made from `lathe::choices` in a frame system

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kept` | `choices` |  | The choices it is kept in |
| `name` | `const char*` | `""` | Its name in small letters, digits, `-` and `_`, up to 48 letters |
| `lowest` | `bool` | `false` | On when the lowest number is the best, as with times |
| `rows` | `int32_t` | `10` | How many results it keeps, up to 50 |

| Method | What it does |
| --- | --- |
| `int32_t count ( )` | How many results it holds |
| `board_row row ( int32_t place )` | The result at a place, counted from 0 |
| `int32_t place_of ( double value )` | The place a result would get, or -1 when it is not good enough |
| `int32_t add ( double value, const char* who )` | Keeps a result and gives its place, or -1 when it is not good enough |
| `void forget ( )` | Empties the list |

## bags.h

### name_key

The number a name is known by, made from its letters; words in quotes turn into it by themselves

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `key` | `uint32_t` | `0` | `event_key` of the name, or 0 for an empty one |

### find_kind

```cpp
auto find_kind ( const list& rows, name_key what )
```

The row of a data table whose key has this number, or none

### bag_slot

One place in a `bag`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `uint32_t` | `0` | What is in it, as `event_key` of the item's name; 0 when empty |
| `count` | `int32_t` | `0` | How many |
| `worn` | `float` | `0.0f` | How worn it is; a worn item does not stack with others |
| `mark` | `uint32_t` | `0` | A number for the game, such as whether it is put on |

| Method | What it does |
| --- | --- |
| `bool empty ( )` | Whether nothing is in it |

### bag

What an entity carries, in up to 40 slots

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `int32_t` | `24` | How many slots it has, up to 40 (0.0 to 40.0) |
| `held` | `int32_t` | `0` | The slot that is in hand, for the game to use |
| `slots` | `bag_slot [ LATHE_BAG_SLOTS ]` | `{ }` | The slots, in the order they are shown |

| Method | What it does |
| --- | --- |
| `int32_t most ( )` | How many slots can be used, from 0 to 40 |
| `int32_t find ( name_key what )` | The first slot with an item, or -1 |
| `int32_t count ( name_key what )` | How many of an item it holds in all slots |
| `bool has ( name_key what, int32_t amount )` | Whether it holds that many of an item |
| `int32_t room ( name_key what, int32_t stack )` | How many more of an item fit |
| `int32_t add ( name_key what, int32_t amount, int32_t stack, float worn )` | Puts items in, onto the same ones first, and gives how many did not fit |
| `bool take ( name_key what, int32_t amount )` | Takes that many of an item out; false and nothing taken when there are fewer |
| `bag_slot drop ( int32_t slot, int32_t amount )` | Empties a slot, or takes some out of it, and gives what was in it |
| `bool move ( int32_t from, int32_t to, int32_t stack, int32_t amount )` | Moves a slot or a part of it to another: joins the same items and swaps different ones |
| `float weight ( const list& rows )` | The weight of everything, by the `weight` of the rows of a table |

### pickup

Something that lies in the scene and goes into the `bag` of whoever touches it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `item` | `text` |  | The name of the item, as the game's table of items has it |
| `count` | `int32_t` | `1` | How many there are |
| `stack` | `int32_t` | `99` | How many of it fit in one slot of a bag |
| `again` | `float` | `0.0f` | Seconds until it is there again; 0 removes the entity when it was picked up |
| `left` | `float` | `0.0f` | Seconds left until it is there again |
| `touch` | `bool` | `true` | On goes into the bag of whoever touches it; off waits for the game |
| `whole` | `int32_t` | `0` | How many it holds when it comes back; 0 until some of it was taken |

| Method | What it does |
| --- | --- |
| `bool there ( )` | Whether it can be picked up now |

## basics.h

### phase

When in a frame a system runs, in this order

| Value | What it does |
| --- | --- |
| `INPUT` | First, when input has been read |
| `BEFORE_TICK` | Before the main phase of each tick |
| `TICK` | The main phase of each tick, where a game's rules belong |
| `AFTER_TICK` | After the main phase of each tick |
| `FRAME` | Once for each picture, however many ticks it had |
| `DRAW` | While the picture is drawn; the world can only be read |
| `BEFORE_SWAP` | Just before the picture is shown |
| `AFTER_SWAP` | Just after the picture is shown |

### shape_kind

The outline `draw` gives a shape

| Value | What it does |
| --- | --- |
| `BOX` | A box, with round corners when it is given a radius |
| `ELLIPSE` | A circle or an oval |

### shape_fill

How `draw` colors the inside of a shape

| Value | What it does |
| --- | --- |
| `SOLID` | One color |
| `LINEAR` | From one color to another along a line |
| `RADIAL` | From one color in the middle to another at the edge |

### align

Which side text lines up with

| Value | What it does |
| --- | --- |
| `LEFT` | The left |
| `CENTER` | The middle |
| `RIGHT` | The right |

### entity

One thing in the world. A component can hold one to link to it, and the link stays right when things are added, removed or saved

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `index` | `uint32_t` | `0` | Its place in the world's table |
| `generation` | `uint32_t` | `0` | Tells it from earlier entities at the same place; 0 is no entity |

| Method | What it does |
| --- | --- |
| `bool valid ( )` | Whether it links to anything. The entity may still be gone: `query.find` tells |

### event_key

```cpp
uint32_t event_key ( const char* name )
```

The number an event's name has in an animation event, worked out while compiling

## building.h

### built_gone

On an entity that builders build for: which of the objects were deleted by hand

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `keys` | `text` |  | The built objects deleted by hand, which are not made again; the editor keeps it |

### built

On an entity that a builder made: which entity it was built for

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `by` | `entity` |  | The entity whose components this was built from; it is made anew when they change |
| `touched` | `text` |  | The components changed by hand, which stay as they are when it is made anew; the editor keeps it |
| `key` | `uint32_t` | `0` | Which of the built objects it is; the editor keeps it |

### path_kind

What is built along a `path_3d`

| Value | What it does |
| --- | --- |
| `PATH_LINE` | Nothing: a way for code to read |
| `PATH_ROAD` | A flat strip with sides |
| `PATH_RIVER` | The surface of water |
| `PATH_PIECES` | Models or patterns side by side |
| `PATH_BENT` | One model repeated and bent along it |

### path_3d

A line through points with a road, a river, a fence or a bent model along it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `points` | `vector3 [ LATHE_PATH_POINTS ]` | `{ { - 5.0f , 0.0f , 0.0f } , { 5.0f , 0.0f , 0.0f } }` | The points it runs through, in the entity's frame |
| `count` | `uint32_t` | `2` | How many of the points are used (2.0 to 64.0) |
| `kind` | `uint32_t` | `PATH_ROAD` | What is built along it: nothing, a road, the water of a river, pieces side by side such as a fence, or a model bent along it |
| `width` | `float` | `4.0f` | How wide a road or river is |
| `thick` | `float` | `0.2f` | How deep a road's sides go, and how tall the plain boards of pieces without a file are |
| `spacing` | `float` | `2.0f` | How far apart pieces stand and how long each stretch of a road is; it gives a little so that they fit |
| `lift` | `float` | `0.05f` | How far above the path or the ground it lies |
| `file` | `text` |  | The model of a piece or of what is bent, long along x. Pieces can also be a .pattern |
| `post` | `text` |  | A model or .pattern that stands between the pieces and at both ends |
| `material` | `text` |  | The material of what is built; empty keeps the model's own |
| `closed` | `bool` | `false` | Joins the last point to the first |
| `smooth` | `bool` | `true` | Bends through the points instead of turning at each |
| `ground` | `bool` | `true` | Lies on the terrain below or above it |
| `solid` | `bool` | `true` | Things stand on it and run into it; water never is |
| `upright` | `bool` | `true` | Pieces stand straight up on slopes |

### snap_3d

A place where the editor joins one part of a level to another, such as the end of a wall. Its front, -z, points out of the part

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `text` |  | What it is, such as wall or pipe |
| `fits` | `text` |  | The kinds it joins, with a space between them; empty joins its own kind |
| `reach` | `float` | `1.0f` | How near another one must come to be joined, in meters |
| `turn` | `bool` | `true` | Turns what is joined so that both fronts face each other; off moves it only |

### scatter_layer

Which layer of the terrain a `scatter_3d` stands on

| Value | What it does |
| --- | --- |
| `SCATTER_ANYWHERE` | Any |
| `SCATTER_LOWEST` | The material under the layers |
| `SCATTER_LAYER_1` | The first layer |
| `SCATTER_LAYER_2` | The second layer |
| `SCATTER_LAYER_3` | The third layer |

### scatter_3d

Places models or patterns over the ground by rules, such as trees, rocks and houses

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `files` | `text [ LATHE_SCATTER_FILES ]` |  | What is placed: up to four models, or .pattern files |
| `shares` | `float [ LATHE_SCATTER_FILES ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | How often each file is taken beside the others |
| `area` | `vector2` | `{ 40.0f , 40.0f }` | How wide and deep the ground it covers is, around the entity |
| `apart` | `float` | `3.0f` | The least distance between two of them |
| `most` | `uint32_t` | `200` | How many are placed at most; fewer when they do not fit (0.0 to 2000.0) |
| `seed` | `uint32_t` | `1` | Another number places them another way |
| `layer` | `uint32_t` | `SCATTER_ANYWHERE` | Only where this layer of the terrain is painted most |
| `slope` | `vector2` | `{ 0.0f , 35.0f }` | The flattest and the steepest ground they stand on, in degrees (0.0 to 90.0) |
| `heights` | `vector2` | `{ - 10000.0f , 10000.0f }` | The lowest and the highest place they stand at, in the world |
| `size` | `vector2` | `{ 0.8f , 1.2f }` | The smallest and the largest they are made, as a share of the file's size |
| `turn` | `float` | `360.0f` | How far each is turned about its height at most, in degrees (0.0 to 360.0) |
| `lean` | `float` | `0.0f` | 0 stands straight up, 1 stands square on the slope (0.0 to 1.0) |
| `sink` | `float` | `0.0f` | How deep they stand in the ground |
| `clear` | `float` | `1.0f` | How far they stay from the edge of every path |
| `round` | `bool` | `false` | Covers a round area instead of a square one |
| `ground` | `bool` | `true` | Stands on the terrain only; off also places them level with the entity where there is none |
| `solid` | `bool` | `true` | Models are solid |

### block_shape

The shape of a `block_3d`

| Value | What it does |
| --- | --- |
| `BLOCK_BOX` | A box |
| `BLOCK_RAMP` | A slope that rises along x |
| `BLOCK_CYLINDER` | A round pillar |
| `BLOCK_CONE` | A round pillar that ends in a point |
| `BLOCK_STAIRS` | Steps that rise along x |

### letters_side

Where a `text_3d` begins

| Value | What it does |
| --- | --- |
| `LETTERS_LEFT` | Each line begins at the entity |
| `LETTERS_CENTER` | The entity is in the middle of each line |
| `LETTERS_RIGHT` | Each line ends at the entity |

### text_3d

Words as solid letters, built by the editor from a font

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `words` | `text` |  | What it says; \n starts a new line |
| `font` | `text` |  | A TrueType or OpenType font; empty takes Lathe's own letters of squares |
| `material` | `text` |  | The material of the letters |
| `edge_material` | `text` |  | The material of their sides and edges; empty takes that of the letters |
| `size` | `float` | `1.0f` | How tall the letters are, from the lowest to the highest |
| `depth` | `float` | `0.2f` | How thick they are |
| `edge` | `float` | `0.0f` | How wide the slanted edge around their faces is |
| `spacing` | `float` | `1.0f` | How far apart lines are, as a share of what the font wants |
| `gap` | `float` | `0.0f` | Extra room between letters |
| `wrap` | `float` | `0.0f` | How wide a line may be before it breaks; 0 never breaks it |
| `align` | `uint32_t` | `LETTERS_CENTER` | Where the entity is on each line |
| `solid` | `bool` | `false` | Things stand on it and run into it |

### overhead_3d

An area the editor draws from straight above into a picture, for a map in the game. The entity is at its middle and top

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The picture the editor draws it into |
| `size` | `vector2` | `{ 50.0f , 50.0f }` | How wide and how deep the area is, with this entity in its middle |
| `height` | `float` | `100.0f` | How far below this entity it still sees; what is above the entity is left out, so each floor can have a picture |
| `pixels` | `uint32_t` | `1024` | How many pixels the longer side of the picture has (16.0 to 4096.0) |

### overhead_spot

```cpp
vector2 overhead_spot ( const overhead_3d& map, const position& place, const rotation& turn, const position& of )
```

Where a place is on the picture: 0 is the left and the top edge, 1 the right and the bottom

### overhead_holds

```cpp
bool overhead_holds ( const overhead_3d& map, const position& place, const rotation& turn, const position& of )
```

Whether a place is inside the area, for picking the floor someone is on

### rows_kind

How the copies of a `rows_3d` stand

| Value | What it does |
| --- | --- |
| `ROWS_LINE` | One after another, `step` apart |
| `ROWS_GRID` | `across` of them on each side, `step` apart |
| `ROWS_RING` | Around the entity, `radius` away |
| `ROWS_PATH` | Along a `path_3d`, evenly spread |

### rows_3d

Draws many copies of a model or plain shape in a line, a grid, a ring or along a path. A `material_3d` on the entity dresses them. They are only drawn: nothing collides with them

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The model that is repeated; empty takes the plain shape |
| `along` | `entity` |  | The entity whose path_3d the copies follow in the path kind; none takes the path on this entity |
| `kind` | `uint32_t` | `ROWS_LINE` | How the copies stand: in a line, a grid, a ring or along a path |
| `count` | `uint32_t` | `10` | How many copies a line, ring or path has (0.0 to 8192.0) |
| `across` | `uint32_t [ 3 ]` | `{ 5 , 1 , 5 }` | How many copies a grid has across, up and deep; at most 8192 in all (1.0 to 1024.0) |
| `shape` | `uint32_t` | `MESH_3D_CUBE` | The plain shape that is repeated when there is no file |
| `step` | `vector3` | `{ 1.5f , 1.5f , 1.5f }` | From one copy of a line to the next, and the room between the copies of a grid |
| `turn_step` | `vector3` |  | How far each copy is turned beyond the one before it, in degrees about x, y and z |
| `grow` | `float` | `1.0f` | How large each copy is beside the one before it; 1 keeps them the same |
| `radius` | `float` | `5.0f` | How far the copies of a ring stand from the entity |
| `arc` | `float` | `360.0f` | How much of a full ring they fill, in degrees (-360.0 to 360.0) |
| `mess` | `vector3` |  | How far each copy is moved at random at most |
| `mess_turn` | `vector3` |  | How far each copy is turned at random at most, in degrees |
| `mess_size` | `float` | `0.0f` | How much larger or smaller each copy is at random at most (0.0 to 1.0) |
| `seed` | `uint32_t` | `1` | Another number places the random part another way |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color of the first copy |
| `color_end` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color of the last copy; the ones between are mixed |
| `middle` | `bool` | `true` | Lines and grids have the entity in their middle instead of at their first copy |
| `face` | `bool` | `true` | The copies of a ring look outward and those along a path look along it |

### push_shape

Where a `push_3d` acts

| Value | What it does |
| --- | --- |
| `PUSH_BALL` | Inside a ball, or an egg when its sides differ |
| `PUSH_BOX` | Inside a box |
| `PUSH_ALL` | Everywhere |

### push_3d

Moves, turns, sizes and tints the copies of `rows_3d` that it reaches, wherever it is at that moment

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `only` | `entity` |  | The one entity with rows_3d it acts on; none acts on every one it reaches |
| `shape` | `uint32_t` | `PUSH_BALL` | Where it acts: inside a ball, inside a box or everywhere |
| `size` | `vector3` | `{ 6.0f , 6.0f , 6.0f }` | How wide, tall and deep the ball or box is, turned and sized with the entity |
| `soft` | `float` | `1.0f` | How much of the way to its middle it fades in; 0 acts in full up to its edge (0.0 to 1.0) |
| `wave` | `float` | `0.0f` | How many waves for each meter along its x it acts in; 0 acts evenly |
| `speed` | `float` | `1.0f` | How many waves pass each second |
| `mess` | `float` | `0.0f` | How much its strength differs from copy to copy (0.0 to 1.0) |
| `move` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | How far it moves the copies, in its own directions |
| `away` | `float` | `0.0f` | How far it moves them away from its middle; below 0 pulls them in |
| `turn` | `vector3` |  | How far it turns them, in degrees about its x, y and z |
| `grow` | `float` | `1.0f` | How large it makes them; 1 leaves their size, 0 hides them |
| `tint` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 0.0f }` | The color it gives them; the last number says how much of it |

### blockout_3d

Makes one solid model of the blocks below it, for trying out a level

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `material` | `text` |  | The material of the blocks that name none |
| `stamp` | `uint32_t` | `0` | What the blocks looked like when it was last built; the editor keeps it |
| `solid` | `bool` | `true` | Things stand on it and run into it |

### block_3d

A shape that is added to the `blockout_3d` above it or cut out of it. The entity's scale is its size

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `BLOCK_BOX` | A `block_shape` |
| `sides` | `uint32_t` | `16` | How many sides a cylinder or cone has, and how many steps stairs have (3.0 to 32.0) |
| `material` | `text` |  | The material of its faces, also of the walls it cuts; empty takes the blockout's |
| `cut` | `bool` | `false` | Takes its shape out of the blocks before it instead of adding to them |

### path_parts

```cpp
int32_t path_parts ( const path_3d& path )
```

How many stretches between points a path has

### path_point

```cpp
vector3 path_point ( const path_3d& path, int32_t index )
```

One of its points; past the ends of a closed path it goes around

### path_spot

```cpp
vector3 path_spot ( const path_3d& path, int32_t part, float share )
```

The place on one stretch, with `share` from 0 to 1, in the entity's frame

## cameras.h

### camera_rig_way

How a `camera_rig` moves its camera

| Value | What it does |
| --- | --- |
| `CAMERA_RIG_ORBIT` | Circles the target at a distance, turned by `swing` and `tilt` |
| `CAMERA_RIG_TRAIL` | The same, but swings round behind the target by itself, as for a car |
| `CAMERA_RIG_WATCH` | Stays where it is and turns to the target |
| `CAMERA_RIG_RAIL` | Rides along a row of points beside the target and turns to it |

### camera_rig

Moves a `camera_3d` after a target and keeps it out of walls

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `entity` |  | What it films |
| `second` | `entity` |  | A second one to keep in view; the camera moves back as they part |
| `rail` | `entity` |  | For a rail: the entity whose children are its points, in order |
| `way` | `uint32_t` | `CAMERA_RIG_ORBIT` | Circles the target, swings round behind it, stays and turns to it, or rides along a rail |
| `swing` | `float` | `0.0f` | How far it is turned around the target, in radians |
| `tilt` | `float` | `- 0.25f` | How far it looks up, in radians; below 0 it looks down |
| `lowest` | `float` | `- 1.3f` | The lowest tilt a player can look (-1.57 to 1.57) |
| `highest` | `float` | `1.0f` | The highest tilt a player can look (-1.57 to 1.57) |
| `distance` | `float` | `4.0f` | Meters from the target |
| `nearest` | `float` | `0.4f` | How near a wall may push it, in meters |
| `edge` | `float` | `1.3f` | For two targets: the room around them, 1 just fits them in (1.0 to 10.0) |
| `settle` | `float` | `0.15f` | About how many seconds it takes to catch up; 0 is at once |
| `turning` | `float` | `0.1f` | About how many seconds a watching camera takes to turn; 0 is at once |
| `trailing` | `float` | `0.8f` | About how many seconds a trailing camera takes to swing behind the target |
| `size` | `float` | `0.2f` | How wide the camera is when it looks for walls, in meters (0.01 to 5.0) |
| `about` | `vector3` | `{ 0.0f , 1.5f , 0.0f }` | The point it films, from the target's place, in meters |
| `side` | `vector3` |  | Moves the camera over a shoulder: right, up and back, in meters |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the collider layers that keep it out |
| `walls` | `bool` | `true` | On lets walls push it nearer |
| `room` | `float` | `0.0f` | How far from the target it is now |
| `along` | `float` | `0.0f` | For a rail: how far along it is, in meters |
| `focus` | `vector3d` |  | The point it films now, in world space |

| Method | What it does |
| --- | --- |
| `void look ( float across, float up )` | Turns it by a player's look, in radians to the right and up |
| `vector3 ahead ( )` | Which way is forward over the ground for a player who sees through it |

### hands_3d

Draws a model as a player's own hands: with a lens of its own, and never into a wall

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `field_y` | `float` | `50.0f` | The height of its lens in degrees, whatever the camera's is (1.0 to 170.0) |
| `close` | `float` | `0.35f` | How much nearer to the eye it is drawn, at the same size in the picture (0.01 to 1.0) |
| `sway` | `float` | `0.5f` | How much it lags behind when the view turns; 0 not at all (0.0 to 2.0) |
| `bob` | `float` | `0.012f` | How far it swings with each step, in meters; 0 not at all (0.0 to 1.0) |
| `stride` | `float` | `1.6f` | How many meters one step is |
| `casts` | `bool` | `false` | On casts a shadow |

## chance.h

### random

A parameter of any system: random numbers that come out the same on every computer and in every replay

| Method | What it does |
| --- | --- |
| `random_stream start ( entity one )` | A stream of random numbers to draw from. Given an entity, each entity gets numbers of its own |

## checking.h

### check_notes

Where a check of your own says what is wrong with a file

| Method | What it does |
| --- | --- |
| `void say ( const char* words, int32_t line )` | Tells one problem, with its line when it has one |

## controls.h

### input_way

```cpp
uint32_t input_way ( const vector2& move, bool mirrored )
```

The direction a stick or the arrow keys point in, as a digit laid out like a number pad: 5 is none, 4 is left and 6 is right. `mirrored` swaps those two

### input_toward

```cpp
bool input_toward ( uint32_t way, uint32_t digit, bool held )
```

Whether a direction counts as a digit of a motion. `held` also takes the diagonals beside it

### stretch

A part of a tick in which no button changed, from `stretches`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `from` | `float` | `0.0f` | Where in the tick it begins, from 0 to 1 |
| `to` | `float` | `0.0f` | Where in the tick it ends, from 0 to 1 |
| `seconds` | `float` | `0.0f` | How long it lasts |
| `move` | `vector2` |  | The move direction all through it |
| `aim` | `vector2` |  | The aim where it begins |
| `aim_to` | `vector2` |  | The aim where it ends |
| `buttons` | `uint32_t` | `0` | The actions held all through it, one bit each |
| `pressed` | `uint32_t` | `0` | The actions pressed right where it begins |
| `released` | `uint32_t` | `0` | The actions let go right where it begins |

| Method | What it does |
| --- | --- |
| `vector2 aim_at ( float part )` | The aim a part of the way through, from 0 to 1 |

### stretches

Splits a tick wherever a button changed, so movement and shots happen at the moment of the press: `for ( stretch part : stretches ( given, now ) )`

### walker_steer

```cpp
void walker_steer ( walker& who, const input& given, double step, uint32_t jump, uint32_t crouch, uint32_t drop )
```

Moves a `walker` by the player's input, turned to where the player looks. Name the actions that jump, crouch and drop through a thin floor, or leave them 0. Presses count from the moment they were made, not from the next tick

### controls

A parameter of any system but a drawing one: devices beyond the input of the tick, and which controls are on

| Method | What it does |
| --- | --- |
| `void context_on ( const char* name, bool on )` | Turns a named group of bindings on or off, such as the ones for a menu |
| `control read ( const char* action, int32_t player )` | What an action is bound to, with the name to show for it |
| `void shake ( float low, float high, float seconds, bool fade, int32_t pad )` | Shakes a gamepad: how strong the low and high motors run, from 0 to 1, and for how long. -1 shakes the pad played with last |
| `bool key ( const char* name )` | Whether a key is down, by name. For tools and tests; bind an action for anything a player should be able to change |
| `bool mouse ( const char* name )` | Whether a mouse button is down, by name |
| `pad_look pad ( int32_t which )` | One gamepad's sticks, buttons and make |
| `screen_look screen ( )` | The fingers and the pen on a touch screen |
| `void light ( const vector3& color, int32_t pad )` | The color of a gamepad's light |
| `void trigger ( const pad_trigger& one )` | How a trigger of a gamepad resists the finger |
| `void force ( const pad_force& one )` | The force a steering wheel or joystick pushes back with |
| `phone_place place ( )` | Where a phone is, once the player allowed it |
| `phone_heading heading ( )` | Which way a phone points |
| `int32_t pad_of ( int32_t player )` | The gamepad a player of this computer plays with, or -1 |
| `void leave ( int32_t player )` | Frees the place of a player of this computer; whoever presses a button next takes it |

### replay

A parameter of any system: marks moments worth watching again

| Method | What it does |
| --- | --- |
| `void mark ( const char* name, float before, float after )` | Marks this moment by name, with how many seconds to keep before and after it |

## cutscenes.h

### cut_kind

What a `cut_part` does

| Value | What it does |
| --- | --- |
| `CUT_CAMERA` | Makes the camera `target` the live one |
| `CUT_SOUND` | Plays `file`, from the `sound_3d` of `target` when it has one |
| `CUT_WORDS` | Shows `words` as a subtitle |
| `CUT_MOTION` | Plays the motion `words` on the 3D model `target` |
| `CUT_CLIP` | Plays the clip `with` on the `animator_2d` of `target`, which can move any number of any component |
| `CUT_SHOW` | Shows `target` and what is under it |
| `CUT_HIDE` | Hides `target` and what is under it |
| `CUT_SEND` | Sends `words` with `value`, for deeds and code |
| `CUT_SCENE` | Plays the cutscene `target` inside this one |

### cutscene

Plays its parts, the entities with a `cut_part` directly under it, on one timeline

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `length` | `float` | `10.0f` | How long it lasts, in seconds |
| `rate` | `float` | `30.0f` | The frames a second its parts snap to in the editor (1.0 to 240.0) |
| `time` | `float` | `0.0f` | Where it is, in seconds |
| `speed` | `float` | `1.0f` | How fast it plays; 1 is normal |
| `playing` | `bool` | `false` | Plays; the game sets it, or it starts with the scene when it is on here |
| `loop` | `bool` | `false` | Starts over at its end |
| `driven` | `bool` | `false` | Whether another cutscene plays it; the engine keeps it |
| `seen` | `float` | `- 1.0f` | How far it has been played; the engine keeps it |

| Method | What it does |
| --- | --- |
| `void play ( float from )` | Starts it, at a time in seconds |
| `void skip ( )` | Goes to its end: words are still sent and clips reach their last values, but sounds and subtitles on the way are left out |

### cut_part

One stretch of a `cutscene`: a camera, a sound, a subtitle, a motion and more

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `entity` |  | The entity it acts on: the camera that is live, the one that moves, shows, hides or sounds, or the cutscene inside this one |
| `with` | `entity` |  | The clip_2d entity the target's animator plays, for the clip kind |
| `file` | `text` |  | The sound that plays, for the sound kind |
| `words` | `text` |  | The subtitle or its key, the name of the motion inside the target's model, or the word that is sent |
| `speaker` | `text` |  | Who says the subtitle |
| `kind` | `uint32_t` | `CUT_CAMERA` | What it does |
| `lane` | `int32_t` | `0` | The line it stands on; of two cameras at once the one on the higher line is live (0.0 to 63.0) |
| `start` | `float` | `0.0f` | When it begins, in seconds |
| `length` | `float` | `2.0f` | How long it lasts, in seconds |
| `ease` | `float` | `0.0f` | Seconds the view takes to move to this camera, or a motion to fade in; 0 cuts |
| `from` | `float` | `0.0f` | Where in the motion, clip or cutscene it starts, in seconds |
| `value` | `float` | `1.0f` | How loud the sound is, or the number sent with the word |
| `speed` | `float` | `1.0f` | How fast the sound, motion, clip or cutscene plays |
| `loop` | `bool` | `false` | The motion starts over when it is shorter than the part |
| `active` | `bool` | `false` | Whether it is acting; the engine keeps it |
| `held` | `int32_t` | `0` | What it puts back at its end; the engine keeps it |

## desk.h

### desk

The first parameter of an action of your own: runs the editor's commands and answers whoever asked

| Method | What it does |
| --- | --- |
| `bool run ( const char* command, const kinds&  )` | Runs a command of the editor, with a value for each `{}`; no when it was refused |
| `const char* answer ( )` | What the last command gave back, such as the id of a new entity, or why it was refused |
| `int32_t selected_count ( )` | How many entities were selected when the action began |
| `uint64_t selected ( int32_t index )` | The id of a selected entity, by its place in the selection; 0 when there is none |
| `uint64_t owner ( )` | For a builder: the id of the entity it builds for; 0 in an action |
| `void say ( const char* words, const kinds&  )` | Adds to the answer people see when the action is done, with a value for each `{}` |
| `void refuse ( const char* words, const kinds&  )` | Stops the action with a reason; everything it changed is taken back |

## devices.h

### web_state

How far a web request or connection has come

| Value | What it does |
| --- | --- |
| `NONE` | There is no request with that number |
| `WAITING` | Sent, with no answer yet |
| `OPEN` | A connection that is open for messages |
| `DONE` | Answered in full, or closed |
| `FAILED` | Failed; `problem` says why |

### web_request

What to ask a web server, for `web.ask`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `address` | `const char*` | `nullptr` | The address, with `http`, `https`, `ws` or `wss` in front |
| `method` | `const char*` | `"GET"` | What to do there, such as `GET` or `POST` |
| `headers` | `const char*` | `nullptr` | Lines to send in front of the body, one to a line |
| `body` | `const void*` | `nullptr` | What to send |
| `size` | `int64_t` | `0` | Its size, in bytes |
| `words` | `bool` | `false` | Whether the body is text |
| `trusted` | `const char*` | `nullptr` | Certificates as PEM text to trust instead of the computer's own |
| `seconds` | `float` | `30.0f` | How long to wait before giving up |
| `most` | `int64_t` | `16777216` | The most bytes to take as an answer |

### web_answer

What a web server said, from `web.look`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `state` | `web_state` | `web_state :: NONE` | How far it has come |
| `status` | `int32_t` | `0` | The server's number for the outcome, such as 200 or 404 |
| `headers` | `const char*` | `""` | The lines in front of the body |
| `body` | `const char*` | `""` | The answer itself |
| `size` | `int64_t` | `0` | Its size, in bytes |
| `words` | `bool` | `false` | Whether a message is text |
| `problem` | `const char*` | `""` | Why it failed, in words |

### bus_facts

What a sound bus plays right now, from `sounds.listen`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `heard` | `bool` | `false` | Whether there is anything to read yet |
| `level` | `float` | `0.0f` | The average level, from 0 to 1 |
| `peak` | `float` | `0.0f` | The highest level, from 0 to 1 |
| `loudness` | `float` | `- 100.0f` | Loudness over the last 0.4 seconds, in LUFS; -100 is silence |
| `loudness_short` | `float` | `- 100.0f` | Loudness over the last 3 seconds, in LUFS |
| `loudness_whole` | `float` | `- 100.0f` | Loudness since listening began, in LUFS |
| `bands` | `float [ 24 ]` | `{ }` | How strong each of 24 bands is, from low to high notes |
| `rise` | `float` | `0.0f` | How sharply the bands rise now |
| `strikes` | `int32_t` | `0` | How many sudden starts, such as drum hits, were heard so far |
| `struck` | `int64_t` | `- 1` | The frame of the last one on the sound clock; -1 before the first |

### microphone_facts

What the microphone does right now, from `sounds.microphone_look`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `open` | `bool` | `false` | Whether it is on |
| `channels` | `int32_t` | `0` | How many channels it has |
| `sample_rate` | `int32_t` | `0` | Samples a second |
| `level` | `float` | `0.0f` | The average level, from 0 to 1 |
| `peak` | `float` | `0.0f` | The highest level, from 0 to 1 |
| `frames` | `int64_t` | `0` | How many frames it has recorded since it was opened |

### osc_kind

What a value of an OSC message holds

| Value | What it does |
| --- | --- |
| `NOTHING` | Nothing |
| `NUMBER` | A number with a fraction |
| `WHOLE` | A whole number |
| `WORDS` | Text |
| `SWITCH` | On or off |

### osc_value

One value of an OSC message. `osc_message.number` and `text` read it without looking at its kind

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `osc_kind` | `osc_kind :: NOTHING` | What it holds |
| `number` | `float` | `0.0f` | Its number |
| `whole` | `int32_t` | `0` | Its whole number, or 1 for on |
| `words` | `int32_t` | `0` | Where its text begins in the message's `words` |

### osc_message

A message to or from music and light programs that speak OSC

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `address` | `char [ LATHE_OSC_ADDRESS_MOST ]` | `{ }` | Whom it is for, such as `/fader/1` |
| `values` | `osc_value [ LATHE_OSC_VALUES_MOST ]` |  | Its values |
| `count` | `int32_t` | `0` | How many values it has |
| `words` | `char [ LATHE_OSC_WORDS_MOST ]` | `{ }` | The letters of all its text values |

| Method | What it does |
| --- | --- |
| `bool is ( const char* where )` | Whether it has this address |
| `osc_message& add ( float number )` | Adds a number and gives the message back, so calls can follow each other |
| `osc_message& add_whole ( int32_t whole )` | Adds a whole number |
| `float number ( int32_t index )` | A value as a number; 0 when there is none |
| `const char* text ( int32_t index )` | A value as text; empty when it is not text |

## drawing.h

### draw

A parameter of a drawing system: draws flat shapes and text over the picture, in pixels

| Method | What it does |
| --- | --- |
| `void shape ( const lathe::shape& one )` | Draws a shape with every setting `shape` has |
| `void rectangle ( float x, float y, float width, float height, const float* color, float radius )` | Draws a filled box, with round corners when it is given a radius |
| `void frame ( float x, float y, float width, float height, float radius, float thickness, const float* color )` | Draws the outline of a box |
| `void circle ( float x, float y, float radius, const float* color )` | Draws a filled circle |
| `void glow ( float x, float y, float radius, const float* inner, const float* outer )` | Draws a circle that fades from one color in the middle to another at the edge |
| `void line ( float x0, float y0, float x1, float y1, float width, const float* color )` | Draws a line |
| `float text ( const char* words, float size, float x, float y, align how, const float* color )` | Draws a line of text and gives its width |
| `void push ( const float* affine )` | Moves, turns or scales everything drawn until `pop` |
| `void pop ( )` | Ends the last `push` |

## earth.h

### earth_spot

A real place: latitude, longitude and height

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `latitude` | `double` | `0.0` | Degrees north of the equator |
| `longitude` | `double` | `0.0` | Degrees east of Greenwich |
| `height` | `double` | `0.0` | How high it is above the WGS 84 ellipsoid |

### earth_place

Says which real place on Earth its entity stands at, so that the scene can be converted to latitude and longitude and back

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `latitude` | `double` | `0.0` | Degrees north of the equator where this entity stands; south is below 0 (-90.0 to 90.0) |
| `longitude` | `double` | `0.0` | Degrees east of Greenwich where this entity stands; west is below 0 (-180.0 to 180.0) |
| `height` | `double` | `0.0` | How high this entity stands above the WGS 84 ellipsoid that GPS uses, in units |
| `north` | `float` | `0.0f` | Degrees north lies to the left of the scene's far side, negative z; 0 is straight ahead (-180.0 to 180.0) |

### earth_to_scene

```cpp
vector3d earth_to_scene ( const earth_place& level, vector3d origin, const earth_spot& spot )
```

Where a real place is in the scene, from the `earth_place` and the position of its entity

### earth_from_scene

```cpp
earth_spot earth_from_scene ( const earth_place& level, vector3d origin, vector3d place )
```

The latitude, longitude and height of a position in the scene

## graphics.h

### shape_2d

A box or a circle of one color

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `SHAPE_2D_BOX` | Its shape, one of `shape_2d_kind` |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Its color |

### camera_2d

A camera that shows the scene in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `height` | `float` | `10.0f` | Units of the world shown top to bottom |
| `background` | `vector4` | `{ 0.0f , 0.0f , 0.0f , 0.0f }` | The color behind everything; clear draws nothing |
| `pixels` | `float` | `0.0f` | For pixel art, how many art pixels make one unit; 0 is off |
| `view` | `vector4` | `{ 0.0f , 0.0f , 1.0f , 1.0f }` | The part of the window it fills: left, top, width and height, each from 0 to 1 |
| `coarse` | `bool` | `false` | With pixels set, draws at the art's own resolution, so what is turned or stretched keeps to the art's pixels, and scrolls by whole screen pixels |

### follow_2d

Makes a 2D camera follow something

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `entity` |  | The entity to follow |
| `offset` | `vector2` |  | From the target to the middle of the view, in units |
| `box` | `vector2` |  | How much room the target has around the middle before the camera moves, in units; 0, 0 is none |
| `ahead` | `float` | `0.0f` | How many seconds ahead of a moving target the camera looks |
| `settle` | `float` | `0.3f` | Seconds until the camera has nearly caught up; 0 stays on the target |
| `leap` | `float` | `0.0f` | A target that jumps farther than this in one tick is cut to, in units; 0 never cuts |
| `passed` | `float` | `1.0f` | Kept by the engine: how far the blend into the room is, from 0 to 1 |
| `drift` | `vector2` |  | Kept by the engine: the target's speed, smoothed |
| `seen` | `vector2` |  | Kept by the engine: where the target was from the camera |
| `rooms` | `entity [ LATHE_FOLLOW_ROOMS ]` |  | Kept by the engine: the rooms being blended |
| `shares` | `float [ LATHE_FOLLOW_ROOMS ]` | `{ 0.0f , 0.0f , 0.0f , 0.0f }` | Kept by the engine: how much each of them counts |
| `held` | `uint32_t` | `0` | Kept by the engine: how many of them there are |

### room_2d

A part of the level that holds the view while the camera's target is inside it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | Width and height, multiplied by the entity's scale |
| `ease` | `float` | `0.5f` | Seconds the view takes to move into the room; 0 cuts |

### gather_2d

Makes a 2D camera keep a whole group in view

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `group` | `uint32_t` | `0` | The number of the group to keep in view |
| `edge` | `float` | `1.0f` | Room left around the group on every side, in units |
| `least` | `float` | `10.0f` | The smallest height of the view, in units |
| `most` | `float` | `40.0f` | The largest height of the view, in units |
| `settle` | `float` | `0.5f` | Seconds until the zoom has nearly caught up; 0 keeps up exactly |
| `span` | `vector2` |  | Kept by the engine: the width and height the group takes |
| `before` | `vector2` |  | Kept by the engine: the same one tick earlier |
| `held` | `uint32_t` | `0` | Kept by the engine: how many entities are in the group |

### gathered_2d

Puts an entity into the group of a `gather_2d`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `group` | `uint32_t` | `0` | The number of the group it belongs to |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | The width and height kept in view around it, multiplied by the entity's scale |

### parallax_2d

Makes an entity and all under it pass the camera slower or faster than the scene, for backdrops

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `share` | `vector2` | `{ 0.5f , 0.5f }` | How fast it passes the camera across and up: 1 as the scene does, 0.5 half as fast, 0 not at all, above 1 faster, as what is close |
| `from` | `vector2` |  | The point, from the entity, at which the camera sees it where it was placed |

### shot

Which of several cameras shows, and how it takes over

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `rank` | `int32_t` | `0` | The camera with the highest rank shows |
| `ease` | `float` | `1.0f` | Seconds this camera takes to take over; 0 cuts |
| `live` | `bool` | `false` | Kept by the engine: whether this camera is the one that shows |
| `share` | `float` | `0.0f` | Kept by the engine: how much it counted when the blend began |
| `passed` | `float` | `0.0f` | Kept by the engine: how far its blend is, from 0 to 1 |

### parting

Lets two cameras share the screen while two players are near and splits it when they part

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `other` | `entity` |  | The camera that gets the other part of the window |
| `first` | `entity` |  | The entity this camera is for |
| `second` | `entity` |  | The entity the other camera is for |
| `near` | `float` | `8.0f` | Up to this distance between the two, this camera fills the whole window, in units |
| `far` | `float` | `12.0f` | From this distance on, each camera has half of the window, in units |
| `settle` | `float` | `0.3f` | Seconds until the line has nearly caught up; 0 keeps up exactly |
| `stacked` | `bool` | `false` | Puts the other camera below instead of to the right |
| `line` | `float` | `0.0f` | Kept by the engine: the other camera's share of the window, from 0 for one picture to 0.5 for halves |
| `held` | `uint32_t` | `0` | Kept by the engine: whether the line has been placed |

### shake

Lets a camera be shaken

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `reach` | `vector3` | `{ 0.5f , 0.5f , 0.0f }` | The farthest it moves the camera along its own axes, in units |
| `turn` | `float` | `0.0f` | The farthest it turns the camera, in radians; 2D cameras do not turn |
| `speed` | `float` | `12.0f` | How many times a second it changes direction |
| `fade` | `float` | `1.5f` | How much of the amount is lost in a second |
| `amount` | `float` | `0.0f` | How hard it shakes now; jolts add to it (0.0 to 1.0) |

### jolt

Send this event to shake the cameras near a place

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `at` | `vector3` |  | Where it happens |
| `strength` | `float` | `0.5f` | How hard it shakes, from 0 to 1 |
| `radius` | `float` | `0.0f` | How far it is felt |

### mesh_3d_shape

The shape of a `mesh_3d`

| Value | What it does |
| --- | --- |
| `MESH_3D_CUBE` | A cube |
| `MESH_3D_SPHERE` | A sphere |
| `MESH_3D_PLANE` | A flat square that lies down |
| `MESH_3D_CYLINDER` | A cylinder |
| `MESH_3D_CONE` | A cone |
| `MESH_3D_CAPSULE` | A cylinder with round ends |
| `MESH_3D_TORUS` | A ring |
| `MESH_3D_CARD` | A flat square that stands up |

### mesh_3d

A simple shape in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `MESH_3D_CUBE` | Its shape, one of `mesh_3d_shape` |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Its color |
| `metal` | `float` | `0.0f` | 0 for paint, wood or stone, 1 for bare metal (0.0 to 1.0) |
| `rough` | `float` | `0.5f` | 0 for a mirror finish, 1 for chalk (0.0 to 1.0) |

### camera_3d

A camera that shows the scene in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `field_y` | `float` | `60.0f` | The lens's height, in degrees |
| `near` | `float` | `0.1f` | The nearest distance drawn, in meters |
| `far` | `float` | `1000.0f` | The farthest distance drawn, in meters |
| `background` | `vector4` | `{ 0.09f , 0.1f , 0.12f , 1.0f }` | The color behind everything |
| `height` | `float` | `0.0f` | How many meters the view is tall when it has no perspective; 0 uses the lens (0.0 to 100000.0) |
| `shift` | `vector2` | `{ 0.0f , 0.0f }` | Slides the view sideways and up without turning it; 1 is a whole view |
| `view` | `vector4` | `{ 0.0f , 0.0f , 1.0f , 1.0f }` | The part of the window it fills: left, top, width and height, each from 0 to 1 |

### light_3d_kind

What sort of light a `light_3d` is

| Value | What it does |
| --- | --- |
| `LIGHT_3D_SUN` | Light from far away that comes one way everywhere |
| `LIGHT_3D_POINT` | Light from a point, every way |
| `LIGHT_3D_SPOT` | A cone of light |
| `LIGHT_3D_AREA` | Light from a surface, as from a window or a tube |

### light_3d_shape

The surface of an area light

| Value | What it does |
| --- | --- |
| `LIGHT_3D_RECTANGLE` | A rectangle |
| `LIGHT_3D_DISC` | A disc |
| `LIGHT_3D_TUBE` | A tube |
| `LIGHT_3D_BALL` | A ball |

### light_3d_unit

What the strength of a light is measured in

| Value | What it does |
| --- | --- |
| `LIGHT_3D_PLAIN` | A plain number |
| `LIGHT_3D_LUMENS` | Lumens, all the light it gives, as on the box of a bulb |
| `LIGHT_3D_CANDELAS` | Candelas, the light it gives one way |
| `LIGHT_3D_LUX` | Lux, the light that arrives, for the sun |
| `LIGHT_3D_NITS` | Nits, how bright its surface is, for screens |

### post_3d_see_through

How see-through things are put over each other

| Value | What it does |
| --- | --- |
| `POST_3D_SORTED` | From far to near |
| `POST_3D_MIXED` | Mixed for each pixel, so things that cross look right |

### post_3d_anti_aliasing

How edges are smoothed

| Value | What it does |
| --- | --- |
| `POST_3D_ALIASED` | Not at all |
| `POST_3D_SAMPLES_2` | With 2 samples a pixel |
| `POST_3D_SAMPLES_4` | With 4 samples a pixel |
| `POST_3D_SAMPLES_8` | With 8 samples a pixel |
| `POST_3D_SUPERSAMPLE` | By drawing the picture larger; the best and slowest |
| `POST_3D_TEMPORAL` | Over several pictures |

### post_3d_tone

How bright light is brought into what a screen can show

| Value | What it does |
| --- | --- |
| `POST_3D_NONE` | It is cut off |
| `POST_3D_NEUTRAL` | Colors stay close to what they are |
| `POST_3D_FILMIC` | As on film, with more contrast |
| `POST_3D_TRUE_HUE` | Bright colors keep their hue |

### photo_3d

The settings of a real camera: aperture, shutter and iso

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `aperture` | `float` | `4.0f` | The f-number of the lens; a larger one lets in less light (0.5 to 64.0) |
| `shutter` | `float` | `60.0f` | The shutter is open for 1 over this many seconds; 60 is 1/60 of a second (0.01 to 100000.0) |
| `iso` | `float` | `100.0f` | How sensitive the film is; twice as much shows twice the light (1.0 to 1000000.0) |

### exposure_3d

How bright a 3D camera's picture is, and how it adapts to light and dark

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `automatic` | `bool` | `true` | Whether the camera sets its own exposure from what it sees |
| `least` | `float` | `- 4.0f` | The fewest stops of light it may add (-16.0 to 16.0) |
| `most` | `float` | `4.0f` | The most stops of light it may add (-16.0 to 16.0) |
| `low_share` | `float` | `0.1f` | The share of the darkest pixels it ignores (0.0 to 1.0) |
| `high_share` | `float` | `0.9f` | Pixels brighter than this share of the picture are ignored (0.0 to 1.0) |
| `brighten` | `float` | `1.0f` | How fast the view opens up in the dark: at 1 it covers 63% of the way in a second |
| `darken` | `float` | `3.0f` | How fast the view closes in the light: at 1 it covers 63% of the way in a second |
| `shadows` | `float` | `0.0f` | How much dark areas are lifted on their own (0.0 to 1.0) |
| `highlights` | `float` | `0.0f` | How much bright areas are held back on their own (0.0 to 1.0) |
| `dim` | `float` | `0.0f` | Stops added to a scene that is span stops darker than middle gray or more; below 0 a night stays a night (-16.0 to 16.0) |
| `bright` | `float` | `0.0f` | Stops added to a scene that is span stops brighter than middle gray or more; above 0 a desert still glares (-16.0 to 16.0) |
| `span` | `float` | `6.0f` | How many stops from middle gray dim and bright count in full; nearer, they count by their share of the way (0.0 to 16.0) |

### view

The picture that is being drawn, for drawing systems

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `width` | `int32_t` | `0` | Its width, in pixels |
| `height` | `int32_t` | `0` | Its height, in pixels |
| `blend` | `float` | `0.0f` | How far it is between the last tick and the next, from 0 to 1 |
| `time` | `double` | `0.0` | Seconds since the game began, between ticks too |

### shape

A shape for `draw.shape`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `shape_kind` | `shape_kind :: BOX` | What it is, one of `shape_kind` |
| `center` | `float [ 2 ]` | `{ 0.0f , 0.0f }` | Its middle, in pixels |
| `size` | `float [ 2 ]` | `{ 1.0f , 1.0f }` | Its size, in pixels |
| `angle` | `float` | `0.0f` | How it is turned, in radians |
| `radius` | `float` | `0.0f` | How round its corners are |
| `outline` | `float` | `0.0f` | The width of its outline; 0 fills it |
| `color` | `float [ 4 ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Its color |
| `fill` | `shape_fill` | `shape_fill :: SOLID` | How it is filled, one of `shape_fill` |
| `second` | `float [ 4 ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The other color, for a gradient |
| `gradient` | `float [ 4 ]` | `{ 0.0f , 0.0f , 0.0f , 0.0f }` | Where the gradient begins and ends |

### text

Words kept in a component, which `texts` reads and writes

### nested_scene

On the entity that holds another scene placed in this one: which scene it is

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The scene whose entities stand below this one; they follow the changes made in its file |

### scene_region

A box in the level whose scene opens when a visitor comes near and closes when all have left

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `scene` | `text` |  | The scene that opens beside this one when a visitor comes near |
| `size` | `vector3` | `{ 64.0f , 64.0f , 64.0f }` | The size of the box, in units; it stands straight in the world with this entity in its middle |
| `ahead` | `float` | `32.0f` | The scene opens when a visitor is this many units from the box |
| `slack` | `float` | `16.0f` | The scene closes when every visitor is this many units farther away than that |
| `pace` | `int32_t` | `100` | Entities placed each tick while it opens; 0 places all of them at once |

### scene_visitor

The tag of an entity whose place opens and closes scene regions; without any, the cameras do

### scene_note

A note on an entity for the people who make the game; the scene view shows it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `words` | `text` |  | What the note says, for the people who make the game; it stays out of the shipped game |
| `color` | `vector4` | `{ 1.0f , 0.78f , 0.24f , 1.0f }` | The color of its mark in the scene view and in the list of notes |
| `author` | `text` |  | Who wrote it |
| `done` | `bool` | `false` | What it says is taken care of; its mark is hidden in the scene view |

### post_3d

How a 3D camera's picture is finished: smooth edges, bloom and tone

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `exposure` | `float` | `0.0f` | Stops of light added first: 1 doubles, -1 halves (-16.0 to 16.0) |
| `tone` | `uint32_t` | `POST_3D_NEUTRAL` | The curve from light to screen |
| `bloom` | `float` | `0.3f` | How strongly light above the threshold glows; 0 is off (0.0 to 16.0) |
| `bloom_threshold` | `float` | `1.0f` | The brightness, after exposure, where glowing starts |
| `vignette` | `float` | `0.0f` | How much the corners darken (0.0 to 1.0) |
| `saturation` | `float` | `1.0f` | 0 is gray, above 1 more colorful (0.0 to 4.0) |
| `contrast` | `float` | `1.0f` | How far light and dark spread around middle gray (0.0 to 4.0) |
| `anti_aliasing` | `uint32_t` | `POST_3D_SAMPLES_4` | How many points of a pixel tell what covers it; supersample shades four times the pixels, and temporal gathers them over several frames |
| `smoothing` | `float` | `1.0f` | How much stair-stepped edges are smoothed (0.0 to 1.0) |
| `sharpness` | `float` | `0.0f` | How much fine detail is brought out (0.0 to 1.0) |
| `bloom_spread` | `float` | `0.5f` | Where the glow goes: near 0 tight around the light, near 1 far (0.0 to 1.0) |
| `bloom_color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Tints the glow |
| `dirt_strength` | `float` | `1.0f` | How strongly the dirt lights up |
| `dirt` | `text` |  | A picture of smudges on the glass, lit where glow falls on it |
| `grain` | `float` | `0.0f` | How strongly film grain lies over the picture; 0 is off (0.0 to 1.0) |
| `grain_size` | `float` | `1.0f` | How wide its specks are, in pixels of a picture 1080 high (0.1 to 100.0) |
| `see_through` | `uint32_t` | `POST_3D_SORTED` | Sorted draws see-through things one by one, farthest first; mixed weighs them at each pixel, so crossing ones never jump |
| `bloom_shape_size` | `float` | `1.0f` | How much of the picture's height the shape spans around each light (0.01 to 2.0) |
| `bloom_shape` | `text` |  | A picture of the glow around one point of light, such as a star; empty gives a round one |

### filter_3d_stage

When a `filter_3d` changes the picture

| Value | What it does |
| --- | --- |
| `FILTER_3D_PICTURE` | Once it is finished |
| `FILTER_3D_LIGHT` | Before the light is brought into what a screen can show |

### filter_3d

A shader file of the game that changes a camera's picture

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The .shade file or .wires graph that changes the picture |
| `picture` | `text` |  | A picture the code may read with picture_at |
| `own` | `vector4` |  | Four numbers the code reads as at.own |
| `share` | `float` | `1.0f` | How much of the filtered picture is shown over the one before it (0.0 to 1.0) |
| `order` | `int32_t` | `0` | Filters with a lower number come first |
| `stage` | `uint32_t` | `FILTER_3D_PICTURE` | Picture changes what is shown; light changes the scene's light, before glow, exposure and tone |

### pass_3d_stage

Where in the frame a `pass_3d` runs

| Value | What it does |
| --- | --- |
| `PASS_3D_PICTURE` | Once the frame is finished, before filters |
| `PASS_3D_LIGHT` | Before glow, exposure and tone |
| `PASS_3D_SOLID` | After solid things and the sky, before see-through things |
| `PASS_3D_SHOWN` | Last, at the size of the screen |

### pass_3d

A drawing pass of the game in a camera's frame, which reads and writes pictures by name

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The .shade file whose pass function says what is written |
| `picture` | `text` |  | A picture the code may read with picture_at |
| `first` | `text` |  | What first_at reads: light, picture, or a name another pass writes |
| `second` | `text` |  | What second_at reads |
| `third` | `text` |  | What third_at reads |
| `writes` | `text` |  | The name of what it makes, for later passes; empty changes the frame itself |
| `own` | `vector4` |  | Four numbers the code reads as at.own |
| `size` | `float` | `1.0f` | How large what it makes is, beside the frame (0.0625 to 1.0) |
| `order` | `int32_t` | `0` | Passes with a lower number come first |
| `stage` | `uint32_t` | `PASS_3D_PICTURE` | Solid runs before see-through things, light before glow and exposure, picture once the frame is finished, shown last at the size of the screen |
| `keep` | `bool` | `false` | Keeps what it makes for the next frame, where it can read it |

### camera_picture

Draws what a camera sees into a picture for materials, as for a monitor or a mirror

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `text` |  | What materials call what this camera sees: a picture field holding live:NAME shows it |
| `width` | `int32_t` | `512` | How many pixels it is wide (8.0 to 4096.0) |
| `height` | `int32_t` | `512` | How many pixels it is high (8.0 to 4096.0) |

### live_picture

A picture that a compute shader of the game keeps making over, for materials

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `text` |  | What materials and lights call it: a picture field holding live:NAME shows it |
| `file` | `text` |  | The .shade file or .wires graph that makes the next picture out of the last |
| `own` | `vector4` |  | Four numbers the code reads as at.own |
| `width` | `int32_t` | `256` | How many pixels it is wide; a new size starts it over (8.0 to 4096.0) |
| `height` | `int32_t` | `256` | How many pixels it is high (8.0 to 4096.0) |
| `rate` | `float` | `60.0f` | Steps a second; at 0 it is made once and kept (0.0 to 1000.0) |

### live_buffer

Rows of numbers that a compute shader of the game keeps making over, for the code of materials

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `text` |  | What materials call it: a buffer their code reads shows live:NAME |
| `file` | `text` |  | The .shade file with its live_row and the live function that makes the next row out of the last |
| `own` | `vector4` |  | Four numbers the code reads as at.own |
| `rows` | `int32_t` | `1024` | How many rows it has; a new count starts it over (1.0 to 1048576.0) |
| `rate` | `float` | `60.0f` | Steps a second; at 0 it is made once and kept (0.0 to 1000.0) |
| `given` | `buffer < vector4 >` |  | What the game hands to the code, read with given_at |

### flare_3d

Lens flares of a light, or of everything bright

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `strength` | `float` | `1.0f` | How bright the whole flare is |
| `size` | `float` | `1.0f` | How large its parts are; only beside a light (0.0 to 8.0) |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Multiplies its colors |
| `ghosts` | `uint32_t` | `5` | How many discs lie along the line through the middle of the picture (0.0 to 8.0) |
| `spread` | `float` | `1.0f` | How far apart the discs lie (0.0 to 4.0) |
| `halo` | `float` | `0.2f` | How bright its ring is |
| `streak` | `float` | `0.4f` | How bright the line through the light is; only beside a light |
| `turn` | `float` | `0.0f` | Degrees the line is turned; only beside a light |
| `fringe` | `float` | `0.5f` | How far red and blue part in the discs and the ring (0.0 to 2.0) |
| `near` | `float` | `0.3f` | Meters around the light in which nothing hides it, such as its own globe; only beside a light |
| `threshold` | `float` | `1.0f` | How bright a part of the picture must be to flare, white being 1; only on a camera |

### mark_3d

A number by which a camera's filter finds a thing, even a hidden one

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `number` | `uint32_t` | `1` | The number a camera's filter finds where this mesh, model or sprite is, even behind other things; 0 is none (0.0 to 63.0) |

### order_3d

Which see-through thing is drawn over which

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `order` | `int32_t` | `0` | See-through things with a higher number are drawn over those with a lower one, however far they are (-1000.0 to 1000.0) |

### material_3d

The material a mesh or model wears

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The .material file that says how the mesh or model looks |
| `own` | `vector4` |  | Four numbers of this entity alone, for the code of its material to read |

### materials_3d

Materials for single surfaces of a model, by the names the surfaces have in its file

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name_1` | `text` |  | The name a material has in the model's file |
| `file_1` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_2` | `text` |  | The name a material has in the model's file |
| `file_2` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_3` | `text` |  | The name a material has in the model's file |
| `file_3` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_4` | `text` |  | The name a material has in the model's file |
| `file_4` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_5` | `text` |  | The name a material has in the model's file |
| `file_5` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_6` | `text` |  | The name a material has in the model's file |
| `file_6` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_7` | `text` |  | The name a material has in the model's file |
| `file_7` | `text` |  | What its surfaces wear; empty keeps the model's own |
| `name_8` | `text` |  | The name a material has in the model's file |
| `file_8` | `text` |  | What its surfaces wear; empty keeps the model's own |

### values_3d

Up to four numbers or colors of an entity's material, changed for it alone

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name_1` | `text` |  | A number or color of the entity's material, such as rough, or one its code or graph names |
| `value_1` | `vector4` |  | The number in x, or a color's red, green, blue and opacity |
| `name_2` | `text` |  | A number or color of the entity's material, such as rough, or one its code or graph names |
| `value_2` | `vector4` |  | The number in x, or a color's red, green, blue and opacity |
| `name_3` | `text` |  | A number or color of the entity's material, such as rough, or one its code or graph names |
| `value_3` | `vector4` |  | The number in x, or a color's red, green, blue and opacity |
| `name_4` | `text` |  | A number or color of the entity's material, such as rough, or one its code or graph names |
| `value_4` | `vector4` |  | The number in x, or a color's red, green, blue and opacity |

### shared_value

A number or color that materials follow by its name

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `text` |  | The one word materials ask for it by |
| `value` | `vector4` |  | The number in x, or a color's red, green, blue and opacity |

### crease_3d

Darkens corners and creases, and lets lit things light what is near

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `strength` | `float` | `1.0f` | How much corners and creases darken in the light of the sky; 1 is what they really lose, 0 is off (0.0 to 4.0) |
| `reach` | `float` | `0.5f` | How far away things still take light from a point, or throw it there, in meters (0.01 to 100.0) |
| `bounce` | `float` | `0.0f` | How much light lit and glowing things throw on what is near them; 1 is what they really throw, 0 is off (0.0 to 4.0) |
| `rays_reach` | `float` | `0.0f` | How far from the camera rays find what darkens a crease, also things it does not see, in meters; 0 sends none. Needs a graphics card that traces rays (0.0 to 1000.0) |

### mirror_3d

What smooth surfaces mirror

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `strength` | `float` | `1.0f` | How much of the light of nearby things smooth surfaces mirror in place of the sky; 0 is off (0.0 to 1.0) |
| `reach` | `float` | `20.0f` | How far a surface looks for what it mirrors, in meters (0.1 to 1000.0) |
| `thick` | `float` | `0.3f` | How thick things are taken to be, in meters; the camera sees only their front (0.001 to 100.0) |
| `rough` | `float` | `0.5f` | Surfaces rougher than this mirror only the sky (0.05 to 1.0) |
| `rays` | `float` | `1.0f` | How finely rays look for what is mirrored, also behind the camera and around corners: 1 from every pixel, 0.5 from every other, 0 sends none. Needs a graphics card that traces rays (0.0 to 1.0) |
| `rays_reach` | `float` | `300.0f` | Things farther from the camera than this are left out of what rays meet, in meters (1.0 to 100000.0) |
| `rays_rough` | `float` | `0.4f` | Surfaces rougher than this send no rays (0.05 to 1.0) |

### spill_3d

Lights surfaces by what lit things and the open sky throw at them, found with rays

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `strength` | `float` | `1.0f` | How much of the light that lit things and the open sky throw on a surface it takes; 1 is what they really throw, 0 is off (0.0 to 4.0) |
| `rays` | `float` | `0.5f` | How finely rays look for that light: 1 from every pixel, 0.5 from every other, 0 sends none. Works on every graphics card that runs compute steps (0.0 to 1.0) |
| `reach` | `float` | `300.0f` | Things farther from the camera than this are left out of what rays meet, in meters (1.0 to 100000.0) |

### focus_3d

What a 3D camera is focused on, with the rest out of focus

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `entity` |  | An entity to keep in focus; with none, distance counts |
| `distance` | `float` | `10.0f` | Meters ahead of the camera where things are sharp (0.05 to 100000.0) |
| `blur` | `float` | `1.0f` | Multiplies the blur a real lens would give; 0 is off (0.0 to 100.0) |
| `most` | `float` | `0.03f` | The widest a point may spread to each side, as a share of the picture's height (0.0 to 0.1) |
| `blades` | `int32_t` | `0` | Sides of the shape bright points spread into; below 3 it is round (0.0 to 16.0) |
| `lens_samples` | `uint32_t` | `0` | Points of the lens the view is drawn from and averaged over, for films; below 2 the blur is worked out from one picture (0.0 to 128.0) |

### motion_3d

Blurs what moves

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `blur` | `float` | `1.0f` | Multiplies how long the shutter of photo_3d is open; 0 is off (0.0 to 16.0) |
| `camera` | `float` | `1.0f` | How much of the camera's own motion blurs the view (0.0 to 1.0) |
| `most` | `float` | `0.04f` | The longest blur, as a share of the picture's height (0.0 to 0.05) |
| `steps` | `uint32_t` | `16` | Places looked at along a blur; more is smoother and slower (4.0 to 64.0) |

### detail_3d

How far off a model may be from its full shape when it is far away

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `error` | `float` | `1.0f` | Pixels the surface of a far model may be off before a finer level of it is drawn; 0 always draws every triangle (0.0 to 64.0) |
| `fade` | `float` | `0.25f` | How long one level fades into the next, as a share of the distance; 0 switches at once (0.0 to 1.0) |
| `hide` | `bool` | `true` | Leaves out what stands wholly behind solid boxes, which looks the same and takes less work |

### quality_3d_level

How much every 3D camera spends

| Value | What it does |
| --- | --- |
| `QUALITY_3D_LOW` | Little, for slow computers |
| `QUALITY_3D_MEDIUM` | Some |
| `QUALITY_3D_HIGH` | Everything the cameras ask for |
| `QUALITY_3D_OWN` | What the fields below say |
| `QUALITY_3D_DEVICE` | What suits the graphics card the game runs on |

### quality_3d_materials

How much of a material is drawn

| Value | What it does |
| --- | --- |
| `QUALITY_3D_MATERIALS_LOW` | The least |
| `QUALITY_3D_MATERIALS_MEDIUM` | Some of it |
| `QUALITY_3D_MATERIALS_HIGH` | All of it |

### quality_3d

The quality level of the whole scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `level` | `uint32_t` | `QUALITY_3D_HIGH` | How much every camera spends; high draws all that is asked for, own follows the fields below, and device picks low, medium or high by the graphics card |
| `scale` | `float` | `1.0f` | Own: multiplies the size each camera draws 3D at (0.25 to 1.0) |
| `samples` | `uint32_t` | `POST_3D_SUPERSAMPLE` | Own: the most samples a pixel takes; temporal is left as it is |
| `shadows` | `float` | `1.0f` | Own: share of the size of the sun's shadow pictures; 0 draws none (0.0 to 1.0) |
| `detail` | `float` | `1.0f` | Own: how many times further off the surface of a far model may be (1.0 to 64.0) |
| `materials` | `uint32_t` | `QUALITY_3D_MATERIALS_HIGH` | Own: what a material's quality node and at.quality choose by |
| `creases` | `bool` | `true` | Own: whether cameras darken creases |
| `mirrors` | `bool` | `true` | Own: whether surfaces mirror what the camera sees |
| `focus` | `bool` | `true` | Own: whether what is out of focus blurs |
| `motion` | `bool` | `true` | Own: whether what moves blurs |
| `rays` | `float` | `1.0f` | Own: the finest that mirrors and spilled light send rays; 0 sends none (0.0 to 1.0) |
| `slanted` | `int32_t` | `16` | Own: how many times a picture is read along a surface seen at a slant, in powers of two; 1 lets floors blur in the distance (1.0 to 16.0) |
| `halve_world` | `int32_t` | `0` | Own: how many times the pictures of the world, and those inside model files, are halved in size (0.0 to 4.0) |
| `halve_character` | `int32_t` | `0` | Own: how many times the pictures of characters are halved in size (0.0 to 4.0) |
| `halve_weapon` | `int32_t` | `0` | Own: how many times the pictures of weapons are halved in size (0.0 to 4.0) |
| `halve_effect` | `int32_t` | `0` | Own: how many times the pictures of effects are halved in size (0.0 to 4.0) |

### quality_for_card

Which kind of graphics card a `quality_for` asks for

| Value | What it does |
| --- | --- |
| `QUALITY_FOR_ANY` | Any card |
| `QUALITY_FOR_SHARED` | One that is part of the processor and shares its memory |
| `QUALITY_FOR_OWN` | One with memory of its own |

### quality_for_system

Which system a `quality_for` asks for

| Value | What it does |
| --- | --- |
| `QUALITY_FOR_EVERY` | Every system |
| `QUALITY_FOR_WINDOWS` | Windows |
| `QUALITY_FOR_LINUX` | Linux |
| `QUALITY_FOR_MAC` | macOS |

### quality_for

Which computers the `quality_3d` beside it is for

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `card` | `uint32_t` | `QUALITY_FOR_ANY` | The kind of graphics card the quality level beside this is for: shared is part of the processor, own has its own memory |
| `system` | `uint32_t` | `QUALITY_FOR_EVERY` | The system it is for |
| `name` | `text` |  | Part of the name of the graphics cards it is for, in any case; empty is for all |
| `memory_least` | `float` | `0.0f` | The least memory the graphics card has, in gigabytes; 0 asks for none (0.0 to 1024.0) |
| `memory_most` | `float` | `0.0f` | The most memory the graphics card has, in gigabytes; 0 sets no limit (0.0 to 1024.0) |

### zone_3d_shape

Where a `zone_3d` works

| Value | What it does |
| --- | --- |
| `ZONE_3D_BOX` | In a box |
| `ZONE_3D_BALL` | In a ball |
| `ZONE_3D_EVERYWHERE` | Everywhere |

### zone_3d

A part of the world where cameras look different

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `ZONE_3D_BOX` | Where a camera must be to take on the looks of this entity's other components |
| `size` | `vector3` | `{ 4.0f , 4.0f , 4.0f }` | Width, height and depth in meters; a ball is as wide as the first |
| `soft` | `float` | `1.0f` | Meters outside the shape over which the look comes in |
| `share` | `float` | `1.0f` | How much of the look is taken inside (0.0 to 1.0) |
| `order` | `int32_t` | `0` | Where zones overlap, the higher is laid over the lower |

### resolution_3d

How large a 3D camera's picture is drawn before it is scaled to the screen

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `scale` | `float` | `1.0f` | Share of the picture's width and height that 3D is drawn at before it is enlarged; with a rate, the most of it (0.25 to 1.0) |
| `least` | `float` | `0.5f` | The smallest share a rate may bring it down to (0.25 to 1.0) |
| `rate` | `float` | `0.0f` | Frames a second the graphics card should keep up with; the scale moves to hold it. 0 keeps the scale (0.0 to 1000.0) |
| `sharp` | `float` | `0.25f` | How much edges are sharpened when the picture is enlarged (0.0 to 1.0) |

### lens_3d

The lens of a 3D camera: how it bends and fringes the picture

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `bend` | `float` | `0.0f` | Above 0 bulges the picture out, below pinches it in (-1.0 to 1.0) |
| `wide` | `float` | `0.0f` | Keeps things near the sides of a wide view from stretching (0.0 to 1.0) |
| `fringe` | `float` | `0.0f` | Parts red and blue toward the edges (0.0 to 10.0) |

### light_3d

A light in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `LIGHT_3D_SUN` | What sort of light it is, one of `light_3d_kind` |
| `color` | `vector4` | `{ 1.0f , 0.97f , 0.92f , 1.0f }` | Its color |
| `intensity` | `float` | `1.0f` | How strong it is, counted in the unit below |
| `unit` | `uint32_t` | `LIGHT_3D_PLAIN` | Plain is a share of full white and does not depend on the camera; the real units do, and a sun counts any of them as lux |
| `kelvin` | `float` | `0.0f` | The temperature of its white, multiplied by the color: a candle is 1900, a bulb 2700, daylight 6500; 0 leaves the color alone (0.0 to 25000.0) |
| `range` | `float` | `10.0f` | How far a point, spot or area light reaches, in meters |
| `cone` | `float` | `45.0f` | A spot light's full angle, in degrees (1.0 to 179.0) |
| `inner` | `float` | `30.0f` | The angle inside the cone at full strength, in degrees (0.0 to 179.0) |
| `shadows` | `bool` | `true` | Whether the light casts shadows |
| `traced` | `bool` | `false` | Whether rays find what stands between a surface and the light, for shadows sharp where they start and soft far away. Needs a graphics card that traces rays; others draw shadow pictures. The three nearest traced lamps in view get a ray each in every pixel, the others share three |
| `shadow_reach` | `float` | `270.0f` | How far from the camera the sun casts shadows, in meters (1.0 to 10000.0) |
| `rings` | `uint32_t` | `4` | How many shadow pictures lie around the camera, each reaching farther (1.0 to 12.0) |
| `ring_step` | `float` | `3.0f` | How many times farther each ring reaches than the one inside it (1.1 to 16.0) |
| `ring_blend` | `float` | `0.15f` | The share of a ring over which it fades into the next (0.0 to 1.0) |
| `ring_size` | `uint32_t` | `1024` | How many texels each shadow picture is across; twice as many are twice as sharp and take four times the memory (256.0 to 4096.0) |
| `contact` | `float` | `0.0f` | How far to look for things so near that shadow pictures miss them, in meters; 0 is off (0.0 to 10.0) |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | The width and height of an area light, times the entity's scale, or of the picture a sun repeats over the ground, in meters |
| `layers` | `uint32_t` | `65535` | The light layers it lights; in a file a mask, 1, 2, 4 and so on, added up (0.0 to 65535.0) |
| `shape` | `uint32_t` | `LIGHT_3D_RECTANGLE` | What glows: a flat rectangle or disc lights what it faces, a tube along X and a ball light all around |
| `wide` | `float` | `0.0f` | How wide the light is, so its shadows soften away from what casts them: meters across a lamp, degrees across the sun, which is really 0.53 wide; 0 keeps them sharp (0.0 to 90.0) |
| `casters` | `uint32_t` | `65535` | The light layers whose things cast shadows in this light; in a file a mask, 1, 2, 4 and so on, added up (0.0 to 65535.0) |
| `shade` | `text` |  | A picture the light shines through or an area light shows, live:NAME for one a live_picture or camera_picture makes, or the .ies light profile of a real lamp |

### grading_3d

Color grading of a 3D camera

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `temperature` | `float` | `6500.0f` | The color of the light that should look white, in kelvin: lower turns the picture bluer, higher warmer (1700.0 to 25000.0) |
| `tint` | `float` | `0.0f` | Takes green out above 0 and adds it below (-1.0 to 1.0) |
| `red` | `vector3` | `{ 1.0f , 0.0f , 0.0f }` | How much of the lit red, green and blue goes into red |
| `green` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | How much of the lit red, green and blue goes into green |
| `blue` | `vector3` | `{ 0.0f , 0.0f , 1.0f }` | How much of the lit red, green and blue goes into blue |
| `lift` | `vector3` |  | Raises the dark end of red, green and blue |
| `gamma` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | Bends the middle of red, green and blue, brighter above 1 |
| `gain` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | Multiplies the red, green and blue that are shown |
| `dark` | `vector4` | `{ 0.5f , 0.5f , 0.5f , 1.0f }` | A tone over the dark parts; middle gray changes nothing, alpha is its strength |
| `bright` | `vector4` | `{ 0.5f , 0.5f , 0.5f , 1.0f }` | A tone over the bright parts; middle gray changes nothing, alpha is its strength |
| `balance` | `float` | `0.0f` | Above 0 more of the picture counts as bright, below 0 less (-1.0 to 1.0) |
| `table_share` | `float` | `1.0f` | How much of the table's look is used (0.0 to 1.0) |
| `table` | `text` |  | A color table, an Adobe .cube file |

### hues_3d

What becomes of each color of a 3D camera's picture

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `red` | `vector3` | `{ 0.0f , 1.0f , 1.0f }` | What becomes of reds: degrees around the color circle, strength of the color and brightness |
| `yellow` | `vector3` | `{ 0.0f , 1.0f , 1.0f }` | What becomes of yellows: degrees around the color circle, strength of the color and brightness |
| `green` | `vector3` | `{ 0.0f , 1.0f , 1.0f }` | What becomes of greens: degrees around the color circle, strength of the color and brightness |
| `cyan` | `vector3` | `{ 0.0f , 1.0f , 1.0f }` | What becomes of cyans: degrees around the color circle, strength of the color and brightness |
| `blue` | `vector3` | `{ 0.0f , 1.0f , 1.0f }` | What becomes of blues: degrees around the color circle, strength of the color and brightness |
| `magenta` | `vector3` | `{ 0.0f , 1.0f , 1.0f }` | What becomes of magentas: degrees around the color circle, strength of the color and brightness |

### atmosphere_3d

Makes a `sky_3d` the sky of real air, lit by the sun

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `blue` | `float` | `1.0f` | How much clear air there is to scatter blue light; 1 is Earth's (0.0 to 10.0) |
| `haze` | `float` | `1.0f` | How much dust and moisture hangs low in the air; 1 is a clear day (0.0 to 100.0) |
| `ozone` | `float` | `1.0f` | How much ozone keeps the sky blue at dusk; 1 is Earth's (0.0 to 10.0) |
| `height` | `float` | `0.0f` | Meters above the sea at which the world's zero height lies |
| `tint` | `bool` | `true` | Whether the sun light is dimmed and reddened by the air it comes through |

### day_3d

Moves the sun by a date, an hour and a place, with the moon and stars at night

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `year` | `int32_t` | `2026` | The year of the date (1901.0 to 2099.0) |
| `month` | `int32_t` | `6` | The month of the date, from 1 (1.0 to 12.0) |
| `day` | `int32_t` | `21` | The day of the month (1.0 to 31.0) |
| `hour` | `float` | `12.0f` | Hours on the clock when play starts; 13.5 is half past one |
| `zone` | `float` | `0.0f` | Hours the clock is ahead of UTC (-14.0 to 14.0) |
| `latitude` | `float` | `40.0f` | Degrees north of the equator (-90.0 to 90.0) |
| `longitude` | `float` | `0.0f` | Degrees east of Greenwich (-180.0 to 180.0) |
| `north` | `float` | `0.0f` | Degrees north is turned from -Z toward +X |
| `pace` | `float` | `0.0f` | Seconds on the clock in each second of play; 60 makes a day last 24 minutes |
| `moonlight` | `float` | `0.02f` | How strongly the full moon lights things, as a share of the sun |
| `moon_size` | `float` | `0.52f` | The moon's disc across, in degrees; 0 hides it (0.0 to 20.0) |
| `stars` | `float` | `1.0f` | How bright the stars are (0.0 to 100.0) |

### sky_3d

The sky behind and above a 3D scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `top` | `vector4` | `{ 0.22f , 0.4f , 0.75f , 1.0f }` | The color straight up |
| `horizon` | `vector4` | `{ 0.65f , 0.74f , 0.85f , 1.0f }` | The color at the horizon |
| `ground` | `vector4` | `{ 0.25f , 0.23f , 0.21f , 1.0f }` | The color straight down |
| `intensity` | `float` | `1.0f` | How bright the three colors are |
| `sun_size` | `float` | `1.0f` | The sun's disc across, in degrees; 0 hides it (0.0 to 20.0) |
| `light` | `float` | `0.5f` | How much of the sky lights surfaces |
| `turn` | `float` | `0.0f` | Degrees the picture turns about the up axis |
| `nits` | `bool` | `false` | Whether its intensity is the sky's brightness in nits, shown through the camera's photo_3d |
| `picture` | `text` |  | A panorama to use in place of the three colors |

### sprite_3d_facing

Which way a `sprite_3d` faces

| Value | What it does |
| --- | --- |
| `SPRITE_3D_FLAT` | The way its entity is turned |
| `SPRITE_3D_CAMERA` | The camera |
| `SPRITE_3D_UPRIGHT` | The camera, but standing upright |

### sprite_3d

A picture in the 3D scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | The picture |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color it is tinted with |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | The card's width and height, in meters |
| `pivot` | `vector2` | `{ 0.5f , 0.0f }` | The point of the picture on the entity's place: 0, 0 is the bottom left, 1, 1 the top right |
| `facing` | `uint32_t` | `SPRITE_3D_FLAT` | Flat turns with the entity, camera faces the camera, upright turns only about the up axis |
| `cutout` | `float` | `0.5f` | Parts of the picture less opaque than this are cut away (0.0 to 1.0) |
| `shadows` | `bool` | `true` | Whether the card casts shadows |
| `smooth` | `bool` | `true` | Off keeps the edges of pixel art hard |

### sprite_2d

A picture in the 2D scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | The picture |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color it is tinted with |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | Width and height, in units |
| `pivot` | `vector2` | `{ 0.5f , 0.5f }` | The point of the picture on the entity's place: 0, 0 is the bottom left, 1, 1 the top right |
| `frame` | `uint32_t` | `0` | The cell of the sheet to show |
| `columns` | `uint32_t` | `1` | Cells across the sheet |
| `rows` | `uint32_t` | `1` | Cells down the sheet |
| `flip_x` | `bool` | `false` | Mirrors it left to right |
| `flip_y` | `bool` | `false` | Turns it upside down |
| `smooth` | `bool` | `false` | Whether its pixels are blended when enlarged; off for pixel art |
| `normals` | `text` |  | A normal map, so 2D lights shape the picture |

### stretch_2d_fill

How the parts of a `stretch_2d` between its edges are filled

| Value | What it does |
| --- | --- |
| `STRETCH_2D_STRETCH` | They are stretched |
| `STRETCH_2D_REPEAT` | They are repeated |
| `STRETCH_2D_WHOLE` | They are repeated a whole number of times |

### stretch_2d

Keeps the edges of a sprite their own size while it is stretched, for panels and platforms

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `cut` | `vector4` | `{ 0.25f , 0.25f , 0.25f , 0.25f }` | The shares of the picture that keep their size: left, bottom, right and top (0.0 to 1.0) |
| `art` | `vector2` | `{ 1.0f , 1.0f }` | The size of the whole picture where nothing is stretched, in units |
| `fill` | `uint32_t` | `STRETCH_2D_STRETCH` | What fills the length between the kept parts: one piece stretched, pieces repeated and cut off, or whole pieces made to fit |
| `hollow` | `bool` | `false` | Leaves the middle out, for a frame |

### order_2d

Where an entity, and everything under it, is drawn among the others

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `layer` | `int32_t` | `0` | Higher layers draw over lower ones, whatever their depth; it adds to the layers of the parents |
| `axis` | `vector2` |  | What lies farther this way draws behind, among things as deep: 0, 1 puts what stands lower in front; 0, 0 is off |
| `foot` | `vector2` |  | The point the axis goes by, from the entity's place, such as the feet of a figure |
| `together` | `bool` | `false` | Draws this entity and all under it as one, with nothing else in between |

### stencil_2d

Lets what an entity draws cut others

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `edge` | `float` | `0.0f` | 0 cuts as softly as the drawing's own alpha; above 0, what is at least this opaque counts as whole and the rest as nothing (0.0 to 1.0) |
| `shown` | `bool` | `false` | Whether the drawing is seen itself besides cutting others |

### cut_2d

Draws an entity only inside or outside what a `stencil_2d` draws

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `by` | `entity` |  | The entity with a stencil_2d whose drawing cuts this one and all under it |
| `outside` | `bool` | `false` | Shows what lies outside the stencil instead of inside it |
| `trims` | `bool` | `false` | The hidden parts cast no 2D shadow either; off, the whole casts as if it were not cut |

### material_2d

The material a 2D entity is drawn with

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The .material file whose color, glow and code change how the entity is drawn |
| `own` | `vector4` |  | Four numbers of this entity alone, for the code of its material to read |

### grid_2d_kind

The grid of a tile map

| Value | What it does |
| --- | --- |
| `GRID_2D_SQUARE` | Squares |
| `GRID_2D_DIAMOND` | Diamonds, for a view from an angle |
| `GRID_2D_HEX_ROWS` | Hexagons in rows |
| `GRID_2D_HEX_COLUMNS` | Hexagons in columns |

### light_2d_kind

What sort of light a `light_2d` is

| Value | What it does |
| --- | --- |
| `LIGHT_2D_POINT` | Light from a point, every way |
| `LIGHT_2D_GLOBAL` | The same light everywhere |
| `LIGHT_2D_SPOT` | A cone of light |
| `LIGHT_2D_AREA` | Light from a box |
| `LIGHT_2D_SUN` | Light that comes one way everywhere |

### light_2d

A light in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `LIGHT_2D_POINT` | What sort of light it is, one of `light_2d_kind` |
| `color` | `vector4` | `{ 1.0f , 0.86f , 0.62f , 1.0f }` | Its color |
| `intensity` | `float` | `1.0f` | How strong it is |
| `radius` | `float` | `4.0f` | How far the light reaches, in units; for a sun, how long its shadows are |
| `shadows` | `bool` | `false` | Whether solid tile maps and 2D colliders cast shadows from this light |
| `height` | `float` | `1.0f` | How far above the picture the light stands; it matters for sprites with normals |
| `soft` | `float` | `0.0f` | The radius of the light itself, in units; larger makes softer shadow edges |
| `cone` | `float` | `60.0f` | Degrees across a spot's whole cone (1.0 to 360.0) |
| `inner` | `float` | `40.0f` | Degrees across the part of a spot that is fully lit (0.0 to 359.0) |
| `size` | `vector2` | `{ 2.0f , 0.5f }` | Width and height of an area light, in units |
| `picture` | `text` |  | A picture that shapes the light |
| `code` | `text` |  | A .shade file whose shine and shadow functions say how the light falls off and how its shadows look |
| `own` | `vector4` | `{ 0.0f , 0.0f , 0.0f , 0.0f }` | Four numbers of this light alone, for its code to read |

### shadow_2d_source

What casts a shadow in 2D light

| Value | What it does |
| --- | --- |
| `SHADOW_2D_SPRITE` | The outline of the sprite |
| `SHADOW_2D_COLLIDER` | The collider |
| `SHADOW_2D_NONE` | Nothing |

### shadow_2d

How an entity casts shadows in 2D light

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `from` | `uint32_t` | `SHADOW_2D_SPRITE` | What casts the shadow: the sprite's own outline, the entity's collider or tiles, or nothing |
| `tolerance` | `float` | `1.0f` | How far the outline may stray from the sprite's edge, in pixels of its picture; larger is simpler (0.25 to 64.0) |

### glow_2d

Lets an entity give off light in a scene with a `flood_2d`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The light it gives off, times its own colors |
| `intensity` | `float` | `1.0f` | How bright it glows; at 0 it only stops and returns light (0.0 to 64.0) |
| `bounce` | `float` | `0.6f` | The share of the light falling on it that it returns (0.0 to 1.0) |

### flood_2d

Lets light spread through the whole 2D view and off its walls

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `strength` | `float` | `1.0f` | Multiplies the light that spreads; at 0 none does (0.0 to 16.0) |
| `sky` | `vector4` | `{ 0.0f , 0.0f , 0.0f , 1.0f }` | The light that comes in from outside the view, on every side |
| `depth` | `float` | `0.4f` | How far light reaches into solid things before it has faded, in units |
| `pixels` | `uint32_t` | `2` | Light is worked out once for this many pixels each way; more is faster and softer (1.0 to 16.0) |
| `bounces` | `uint32_t` | `2` | How often light comes back from what it falls on; 2 costs nearly twice as much (1.0 to 2.0) |

### flipbook

Plays the cells of a sprite sheet one after another

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `first` | `uint32_t` | `0` | The first cell |
| `count` | `uint32_t` | `1` | How many cells it plays |
| `rate` | `float` | `12.0f` | Cells a second |
| `time` | `float` | `0.0f` | The second it is at |
| `loop` | `bool` | `true` | Whether it starts over at its end |
| `playing` | `bool` | `true` | Whether it plays |

### cels_2d_cell

What cels_2d.cell can hold besides a name

| Value | What it does |
| --- | --- |
| `CELS_2D_CLIPS` | Plays clips and shows no single cell |

### cels_2d

Plays the clips of a drawn sprite sheet, by their names

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `sheet` | `text` |  | A .cels file: the cells, looks and clips of a sprite sheet |
| `first` | `text` |  | The clip it starts with; empty is the file's first |
| `wears` | `text` |  | The look it starts with; empty is the one a parent wears, or else the file's first |
| `clip` | `uint32_t` | `0` | The clip a script set, as event_key of its name; 0 is the first |
| `look` | `uint32_t` | `0` | The look a script set, as event_key of its name; 0 is the first |
| `time` | `float` | `0.0f` | Seconds into the clip |
| `speed` | `float` | `1.0f` | How fast it plays; 2 is twice as fast, 0 stands still |
| `playing` | `bool` | `true` | Whether it plays |
| `cell` | `uint32_t` | `0` | The cell a script shows, as event_key of its name; 0 is the one below |
| `leaving` | `uint32_t` | `0` | Kept by the engine: the clip that fades out |
| `left` | `float` | `0.0f` | Kept by the engine: seconds into the clip that fades out |
| `blend` | `float` | `0.0f` | Kept by the engine: seconds the fade from one clip to the next takes |
| `passed` | `float` | `0.0f` | Kept by the engine: seconds of the fade that are over |
| `shows` | `text` |  | The one cell it shows, by its name, in place of a clip; empty plays the clip |

| Method | What it does |
| --- | --- |
| `void show ( const char* name )` | Shows one cell of the sheet, by its name, in place of a clip |
| `void play ( const char* name, float over )` | Starts a clip from its beginning |
| `void keep ( const char* name, float over )` | Plays a clip, and lets it go on when it plays already |
| `void wear ( const char* name )` | Changes the look of the sprite, by its name |
| `bool is ( const char* name )` | Whether this clip plays |

### peg_2d

Keeps an entity on a named point of its parent's sprite, frame by frame

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `point` | `text` |  | The named point of the parent's cel sheet this entity stays on |
| `turns` | `bool` | `true` | Whether it turns the way the point does; it needs a rotation_2d |
| `mirrors` | `bool` | `true` | Whether its own sprite is mirrored when the parent's is flipped |

### cels_event_2d

The event of a mark that is passed, or of a clip that ends

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The entity that plays the clip |
| `clip` | `uint32_t` | `0` | The clip's name as a number, to compare with `event_key` |
| `key` | `uint32_t` | `0` | The mark's name as a number, to compare with `event_key` |
| `time` | `float` | `0.0f` | The second of the clip |
| `ended` | `bool` | `false` | Whether the clip ended |

### particles_3d_blend

How particles are put over what is behind them

| Value | What it does |
| --- | --- |
| `PARTICLES_3D_ALPHA` | They cover it, as smoke does |
| `PARTICLES_3D_ADD` | They add light to it, as fire does |

### gradient

Colors that change along a line, from 0 to 1

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `keys` | `uint32_t` | `0` | How many colors it has, up to 8 |
| `at` | `float [ 8 ]` | `{ }` | Where each of them is |
| `colors` | `vector4 [ 8 ]` | `{ }` | The colors |

### curve

A line through up to 8 points, for a value that changes

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `keys` | `uint32_t` | `0` | How many points it has |
| `at` | `float [ 8 ]` | `{ }` | Where each of them is, from 0 to 1 |
| `level` | `float [ 8 ]` | `{ }` | How high each of them is |

### kick

How a camera moves when it is jolted, drawn as curves

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `across` | `curve` | `{ 1 }` | How far it moves to the right over its length |
| `up` | `curve` | `{ 4 , { 0.0f , 0.15f , 0.5f , 1.0f } , { 0.0f , 1.0f , - 0.25f , 0.0f } }` | How far it moves up over its length |
| `forward` | `curve` | `{ 1 }` | How far it moves forward over its length |
| `tilt` | `curve` | `{ 1 }` | How far it looks up over its length; 2D cameras do not turn |
| `swing` | `curve` | `{ 1 }` | How far it looks to the left over its length; 2D cameras do not turn |
| `roll` | `curve` | `{ 1 }` | How far it leans to the left over its length; 2D cameras do not turn |
| `reach` | `float` | `0.3f` | What a level of 1 moves the camera, in units |
| `turn` | `float` | `0.05f` | What a level of 1 turns the camera, in radians |
| `lasts` | `float` | `0.4f` | The length of the curves, in seconds |
| `strength` | `float` | `0.0f` | How hard it plays now; a jolt sets it and starts the curves (0.0 to 1.0) |
| `age` | `float` | `0.0f` | Kept by the engine: seconds since it started |
| `moved` | `vector3` |  | Kept by the engine: what was left of the kick before it, fading |
| `turned` | `vector3` |  | Kept by the engine: the turn that was left of the kick before it |

### particles_3d

Plays a particle effect

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | Each particle's picture; empty draws a soft round dot |
| `start` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color at birth |
| `end` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 0.0f }` | The color at death |
| `size_start` | `float` | `0.3f` | The size at birth, in meters |
| `size_end` | `float` | `0.1f` | The size at death, in meters |
| `rate` | `float` | `20.0f` | Particles born each second |
| `life` | `float` | `2.0f` | Seconds each particle lives |
| `speed` | `float` | `2.0f` | Meters a second they leave at |
| `spread` | `float` | `25.0f` | Degrees around the entity's up side they leave within |
| `gravity` | `float` | `1.0f` | How hard they are pulled down; below zero they rise |
| `blend` | `uint32_t` | `PARTICLES_3D_ADD` | Add glows over what is behind, alpha covers it |
| `most` | `uint32_t` | `500` | The most alive at once; the oldest go first (0.0 to 4096.0) |
| `playing` | `bool` | `true` | Whether it gives off new particles |
| `color_over_life` | `gradient` |  | Multiplies the color from birth, at the left, to death, at the right |
| `wind` | `float` | `0.0f` | How much of the scene's wind carries them: 1 for smoke and dust, 0 for none (0.0 to 4.0) |

### film

Plays a film for whatever shows its picture

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | A film, a GIF, the first of a numbered row of pictures such as shot_0001.png, or the web address of a film |
| `screen` | `text` |  | The picture name that shows it; empty is the name of the file |
| `bus` | `text` |  | The mixer bus its sound plays through; empty is the master |
| `time` | `double` | `0.0` | Seconds from its start (0.0 to 360000.0) |
| `length` | `double` | `0.0` | Seconds it runs, filled in as it plays |
| `speed` | `float` | `1.0f` | The sound keeps its pitch (0.05 to 8.0) |
| `volume` | `float` | `1.0f` | How loud it is (0.0 to 4.0) |
| `playing` | `bool` | `true` | Whether it plays |
| `loop` | `bool` | `false` | Whether it starts over at its end |
| `ended` | `bool` | `false` | Turns on when it reaches its end, and off when it plays again |

### shaped_3d

Triangles that a system makes

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 0.8f , 0.8f , 0.8f , 1.0f }` | The color of its surface, unless it has a material |
| `metal` | `float` | `0.0f` | How metallic it is (0.0 to 1.0) |
| `rough` | `float` | `0.5f` | How rough it is (0.0 to 1.0) |
| `shadows` | `bool` | `true` | Whether it casts shadows |
| `smooth` | `bool` | `true` | Whether triangles that share points are shaded as one bent surface when no normals are given |
| `points` | `buffer < vector3 >` |  | The points |
| `normals` | `buffer < vector3 >` |  | The way the surface faces at each point |
| `across` | `buffer < vector2 >` |  | The place in the picture for each point |
| `corners` | `buffer < uint32_t >` |  | The points of each triangle, three at a time |

### line_3d

A round line or cable through points

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 0.8f , 0.8f , 0.8f , 1.0f }` | The color of its surface, unless it has a material |
| `radius` | `float` | `0.02f` | Meters from its middle to its surface |
| `sag` | `float` | `0.0f` | Meters the middle of each stretch hangs below a straight line, as a cable does |
| `repeat` | `float` | `0.0f` | Meters along it before a material's picture starts over; 0 keeps the picture square |
| `metal` | `float` | `0.0f` | How metallic it is (0.0 to 1.0) |
| `rough` | `float` | `0.5f` | How rough it is (0.0 to 1.0) |
| `sides` | `uint32_t` | `12` | Flat sides around it; more look rounder up close (3.0 to 64.0) |
| `closed` | `bool` | `false` | Whether it runs from its last point back to its first |
| `smooth` | `bool` | `false` | Whether it bends in a curve through its points instead of turning at each |
| `shadows` | `bool` | `true` | Whether it casts shadows |
| `points` | `buffer < vector3 >` |  | The points, from the entity; without any, it runs through the entity's children |

### trail_3d

A ribbon behind a thing that moves

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 0.8f }` | The color where it is laid |
| `end_color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 0.0f }` | The color it fades to over its seconds |
| `width` | `float` | `0.2f` | Meters across where it is laid |
| `end_width` | `float` | `0.0f` | Meters across at its end |
| `seconds` | `float` | `1.0f` | How long each part of it stays |
| `step` | `float` | `0.1f` | Meters the entity moves between two of its corners |
| `bright` | `float` | `1.0f` | Times its colors; above 1 it blooms |
| `on` | `bool` | `true` | Whether it is being laid; what is laid already stays its seconds |
| `add` | `bool` | `false` | Whether it adds its light to what is behind it, as fire does |
| `picture` | `text` |  | A picture along it, its left side where it is laid |

### tile_map_2d

A level made of tiles

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | The picture with the tiles |
| `cells` | `buffer < uint16_t >` |  | The tile of every cell; 0 is none |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color it is tinted with |
| `cell` | `vector2` | `{ 1.0f , 1.0f }` | The size of one tile, in units |
| `columns` | `uint32_t` | `1` | Tiles across the sheet |
| `rows` | `uint32_t` | `1` | Tiles down the sheet |
| `width` | `uint32_t` | `16` | Tiles across the map |
| `height` | `uint32_t` | `16` | Tiles down the map |
| `smooth` | `bool` | `false` | Whether its pixels are blended when enlarged |
| `solid` | `bool` | `false` | Bodies collide with the painted tiles |
| `joined` | `bool` | `false` | A solid map collides as one outline around its tiles, so bodies slide over the places where tiles meet |
| `placed` | `bool` | `false` | Kept by the engine: the patterns its tiles place stand in the world |
| `layer` | `uint32_t` | `0` | The physics layer of its solid tiles |
| `rules` | `text` |  | A .tiles file that says how tiles blend, move and collide |
| `art` | `vector2` |  | The size a tile's picture is drawn at, in units; 0, 0 is the size of a cell |
| `grid` | `uint32_t` | `GRID_2D_SQUARE` | Square cells, diamonds seen from a corner, or hexagons in rows or in columns |

### tile_object_2d

On what a tile placed: the map and the cell it came from

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `map` | `entity` |  | The map |
| `x` | `int32_t` | `0` | The cell of the map it came from, counted from the left |
| `y` | `int32_t` | `0` | The row of that cell, counted from the bottom |
| `tile` | `uint32_t` | `0` | The tile that placed it. It goes when the cell holds another tile |

### lay_2d

Send this event to change tiles of a map

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `map` | `entity` |  | The map |
| `x` | `int32_t` | `0` | The first cell, from the left |
| `y` | `int32_t` | `0` | The first cell's row |
| `tile` | `uint32_t` | `0` | The tile to lay; 0 takes tiles away |
| `width` | `uint32_t` | `1` | How many cells across |
| `height` | `uint32_t` | `1` | How many rows |

### grains_2d

A field of falling grains, such as sand and water

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kinds` | `text` |  | A .grains file that says what the grains are; empty uses the engine's own kinds |
| `start` | `buffer < uint8_t >` |  | Kept by the editor: the grains the field starts with |
| `cells` | `buffer < uint8_t >` |  | Kept by the engine: the grains as they are now |
| `width` | `uint32_t` | `256` | Cells across the field |
| `height` | `uint32_t` | `144` | Cells up the field |
| `pixels` | `float` | `16.0f` | How many cells make one unit |
| `rate` | `float` | `60.0f` | How many times a second the grains move |
| `waited` | `float` | `0.0f` | Kept by the engine: the time since they last moved |

### pour_2d

Send this event to pour grains into a field, or dig them out

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `into` | `entity` |  | The field |
| `at` | `vector2` |  | Where |
| `radius` | `float` | `0.0f` | How far around that place |
| `kind` | `uint32_t` | `0` | The kind of grain, by its number in the `.grains` file |
| `over` | `bool` | `false` | Whether it takes the place of what is there |

### flatten_3d

Plays a 3D scene as if it were 2D, along the view

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `turn` | `float` | `0.0f` | The view's angle about the up axis, in degrees |
| `step` | `float` | `90.0f` | How far one turn goes, in degrees |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the collider layers that count |
| `meshes` | `bool` | `true` | Whether a mesh with no collider counts as a solid of its shape |
| `height` | `float` | `10.0f` | Meters shown top to bottom, with no perspective; 0 keeps the camera's own lens |
| `ease` | `float` | `0.3f` | Seconds the camera takes to swing round |
| `follow` | `entity` |  | An entity the camera keeps in the middle of the view |
| `distance` | `float` | `50.0f` | How far back from what it follows the camera stands, in meters |
| `request` | `int32_t` | `0` | Add 1 or -1 to turn the view |
| `right` | `vector3` | `{ 1.0f , 0.0f , 0.0f }` | The way that is right in the flattened view |
| `toward` | `vector3` | `{ 0.0f , 0.0f , 1.0f }` | The way toward the camera |

### plane_3d

Holds a 3D body to a plane

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `across` | `vector3` | `{ 1.0f , 0.0f , 0.0f }` | One direction of the plane |
| `up` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | The other direction |
| `spin` | `bool` | `true` | Whether the body may turn in the plane |

### handover_2d

Lets a 2D body leave its plane as a 3D body, and come back

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `leave` | `float` | `0.0f` | Set it to send the body out of its plane, in meters a second |
| `reach` | `float` | `0.1f` | How near the plane counts as back on it, in meters |
| `back` | `bool` | `true` | Whether it comes back when it returns to the plane |
| `free` | `bool` | `false` | Whether it is a 3D body now |

### flat_3d

Puts a 2D drawing into the 3D scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `thickness` | `float` | `0.0f` | How thick the art is, in meters; 0 draws thin cards |
| `layers` | `uint32_t` | `8` | How many slices make the thickness or the relief (2.0 to 32.0) |
| `relief` | `text` |  | A height map that raises the art toward its front |
| `cutout` | `float` | `0.5f` | Parts of the picture less opaque than this are cut away (0.0 to 1.0) |
| `shadows` | `bool` | `true` | Whether it casts shadows |

### depth_3d

Gives each pixel of a sprite its own depth in the 3D scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | Laid out like the art: black is nearest, white farthest |
| `near` | `float` | `0.0f` | Where black sits, in meters |
| `far` | `float` | `1.0f` | Where white sits, in meters |
| `thickness` | `float` | `0.5f` | How thick each part of the art is, in meters |

### pixel_3d

Draws a mesh or model in the 3D scene as pixel art

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `palette` | `text` |  | A picture of the colors every pixel is held to; empty keeps the lit colors |
| `pixels` | `float` | `16.0f` | Pixels a meter; 0 draws the mesh plain |
| `outline` | `vector4` |  | A line one pixel wide round the mesh; an alpha of 0 is none |

### object_2d_shape

The shape of an `object_2d`

| Value | What it does |
| --- | --- |
| `OBJECT_2D_RECTANGLE` | A rectangle |
| `OBJECT_2D_ELLIPSE` | An ellipse |
| `OBJECT_2D_POINT` | A point |
| `OBJECT_2D_POLYGON` | A closed outline |
| `OBJECT_2D_POLYLINE` | An open line |
| `OBJECT_2D_TILE` | A tile |
| `OBJECT_2D_TEXT` | Text |

### object_2d

What an object of a Tiled or LDtk map brings along

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `text` |  | The class it was given there |
| `properties` | `text` |  | Its own properties |
| `points` | `buffer < vector2 >` |  | The points of its outline |
| `size` | `vector2` |  | Its size |
| `shape` | `uint32_t` | `OBJECT_2D_RECTANGLE` | Its shape, one of `object_2d_shape` |

### view_layer

The layer an entity is drawn on

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `layer` | `uint32_t` | `0` | The layer it is drawn on, 0 to 31; a camera whose camera_layers leaves the layer out does not draw it or its shadow (0.0 to 31.0) |

### camera_layers

The layers a camera draws

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `draws` | `uint32_t` | `LATHE_LAYERS_ALL` | The layers this camera draws; anything without a view_layer is on layer 0 |

### wind_3d

The wind that moves materials that sway

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `strength` | `float` | `1.0f` | Multiplies how far materials with sway lean; it blows where the entity faces (0.0 to 10.0) |
| `gusts` | `float` | `0.5f` | How much the wind rises and falls as gusts pass over (0.0 to 1.0) |
| `pace` | `float` | `0.3f` | How many gusts pass in a second (0.0 to 10.0) |
| `reach` | `float` | `0.0f` | How far from its entity it blows, in meters, strongest in the middle; 0 blows everywhere (0.0 to 100000.0) |
| `outward` | `float` | `0.0f` | With a reach: 1 blows away from the entity on every side, as under a helicopter, and 0 where it faces (0.0 to 1.0) |
| `speed` | `float` | `4.0f` | How fast air of strength 1 blows on cloth, hair and particles, in meters a second; 0 leaves them alone (0.0 to 100.0) |

### decal_3d

A picture laid over the surfaces inside a box

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | What is laid over the surfaces; a material_3d on the entity takes its place |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Multiplies the picture; the fourth number is how opaque |
| `size` | `vector3` | `{ 1.0f , 1.0f , 0.5f }` | Width, height and how deep it reaches, in meters |
| `metal` | `float` | `0.0f` | How metallic it is without a material (0.0 to 1.0) |
| `rough` | `float` | `0.8f` | How rough it is without a material (0.0 to 1.0) |
| `turn` | `float` | `75.0f` | Surfaces turned further from it than this many degrees stay bare (0.0 to 89.0) |
| `soft` | `float` | `0.2f` | How gently it fades toward that angle and toward the ends of its depth (0.0 to 1.0) |
| `order` | `int32_t` | `0` | Where decals overlap, the higher is on top |

### splats_3d

A scan drawn as Gaussian splats or as points

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The scan it shows: Gaussian splats or a cloud of points |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Multiplies the colors of the file; the fourth number fades splats, points stay solid |
| `size` | `float` | `1.0f` | Times the size of every splat or point, without moving them apart (0.0 to 10.0) |
| `dot` | `float` | `0.0f` | How wide one point is, in meters; 0 fits the gaps between the points of the file. Splats have their own sizes |
| `brightness` | `float` | `1.0f` | Times how bright it is; a scan already holds its light, so lamps do not change it (0.0 to 10.0) |
| `bands` | `int32_t` | `3` | How finely the colors of splats change as you walk around them; 0 keeps them the same from everywhere (0.0 to 3.0) |

### fog_3d

Fog over a 3D scene

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 0.7f , 0.76f , 0.82f , 1.0f }` | What far things fade into |
| `density` | `float` | `0.02f` | How much of the view a meter of fog takes at the entity's height (0.0 to 10.0) |
| `halves` | `float` | `10.0f` | Meters up until the fog is half as thick; 0 is the same at every height (0.0 to 10000.0) |
| `start` | `float` | `0.0f` | Meters from the camera that stay clear |
| `most` | `float` | `1.0f` | How much of a far thing the fog may hide (0.0 to 1.0) |
| `sun` | `float` | `0.0f` | How brightly the fog glows toward the sun (0.0 to 10.0) |
| `focus` | `float` | `8.0f` | How close to the sun that glow stays; higher is narrower (1.0 to 1000.0) |
| `haze` | `float` | `0.0f` | How much lights and far shapes go soft inside it, not only pale; 0 keeps them sharp (0.0 to 1.0) |
| `haze_spread` | `float` | `0.5f` | Where that softness goes: near 0 tight, near 1 far (0.05 to 0.95) |

### light_layers

Names for the sixteen light layers

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `layer_1` | `text` |  | What light layer 1 is called in the inspector |
| `layer_2` | `text` |  | What light layer 2 is called in the inspector |
| `layer_3` | `text` |  | What light layer 3 is called in the inspector |
| `layer_4` | `text` |  | What light layer 4 is called in the inspector |
| `layer_5` | `text` |  | What light layer 5 is called in the inspector |
| `layer_6` | `text` |  | What light layer 6 is called in the inspector |
| `layer_7` | `text` |  | What light layer 7 is called in the inspector |
| `layer_8` | `text` |  | What light layer 8 is called in the inspector |
| `layer_9` | `text` |  | What light layer 9 is called in the inspector |
| `layer_10` | `text` |  | What light layer 10 is called in the inspector |
| `layer_11` | `text` |  | What light layer 11 is called in the inspector |
| `layer_12` | `text` |  | What light layer 12 is called in the inspector |
| `layer_13` | `text` |  | What light layer 13 is called in the inspector |
| `layer_14` | `text` |  | What light layer 14 is called in the inspector |
| `layer_15` | `text` |  | What light layer 15 is called in the inspector |
| `layer_16` | `text` |  | What light layer 16 is called in the inspector |

### cloud_3d

Clouds in the sky

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | What light becomes in the clouds |
| `cover` | `float` | `0.5f` | How much of the sky they fill: 0 is clear, 1 is overcast (0.0 to 1.0) |
| `uneven` | `float` | `0.5f` | How far cover differs from place to place, which leaves banks and gaps (0.0 to 1.0) |
| `density` | `float` | `0.03f` | How much of the view a meter of cloud takes (0.0 to 1.0) |
| `ragged` | `float` | `0.5f` | How torn their edges are (0.0 to 1.0) |
| `height` | `float` | `1500.0f` | Meters above the world's zero height at which they begin |
| `thick` | `float` | `1000.0f` | Meters from their flat bottoms to the highest tops (1.0 to 20000.0) |
| `size` | `float` | `2000.0f` | Meters from one large cloud to the next (10.0 to 100000.0) |
| `reach` | `float` | `80000.0f` | Meters from the camera by which they have faded into the sky (100.0 to 400000.0) |
| `wind` | `vector2` | `{ 8.0f , 0.0f }` | Meters a second they move toward +X and +Z |
| `shadow` | `float` | `1.0f` | How far they keep the sun from what is below them (0.0 to 1.0) |
| `steps` | `uint32_t` | `64` | In how many steps each line of sight is looked through; more is smoother and slower (8.0 to 256.0) |
| `over` | `bool` | `true` | Clouds also hide solid things inside and behind them, for mountains and flying; off is faster |
| `mirrored` | `bool` | `true` | Shiny things mirror the clouds, and the sky lights the scene through them |

### water_3d

Open water with waves: a pond, a lake or a sea to the horizon

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `color` | `vector4` | `{ 0.02f , 0.2f , 0.24f , 1.0f }` | What deep water looks like where light falls on it |
| `clear` | `float` | `6.0f` | How many meters down it can be seen into (0.05 to 1000.0) |
| `size` | `vector2` |  | Meters across along X and Z about the entity; 0 0 goes on to the horizon |
| `height` | `float` | `0.6f` | Meters from the bottom to the top of its larger waves; 0 is a still surface (0.0 to 60.0) |
| `length` | `float` | `24.0f` | Meters from one large wave to the next (0.5 to 600.0) |
| `direction` | `float` | `0.0f` | Where the waves go, in degrees: 0 along +X, 90 along +Z |
| `spread` | `float` | `0.5f` | How far waves stray from that direction: 0 all go one way, 1 every way (0.0 to 1.0) |
| `steep` | `float` | `0.6f` | How sharp the tops of waves are (0.0 to 1.0) |
| `ripples` | `float` | `0.5f` | How strong the small ripples are that only turn the light (0.0 to 1.0) |
| `foam` | `float` | `0.5f` | How much foam steep waves leave (0.0 to 1.0) |
| `shore` | `float` | `0.6f` | Up to what depth foam lies where water meets something, in meters; 0 lays none (0.0 to 20.0) |
| `speed` | `float` | `1.0f` | How fast waves go; 1 is as fast as real ones (0.0 to 4.0) |
| `seed` | `uint32_t` | `0` | Another number gives other waves of the same kind |

### beam_3d

Lights that show in the fog

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `sun` | `float` | `1.0f` | How brightly the sun shows in the fog (0.0 to 10.0) |
| `lamps` | `float` | `1.0f` | How brightly the other lights show in it (0.0 to 10.0) |
| `forward` | `float` | `0.4f` | How much of the light goes on the way it came: above 0 fog is brightest toward a light, 0 is the same all around (-0.9 to 0.9) |
| `reach` | `float` | `80.0f` | Meters from the camera within which the light shows (1.0 to 1000.0) |
| `steps` | `uint32_t` | `32` | In how many steps the way is looked through; more is smoother and slower (4.0 to 128.0) |

### mist_3d_shape

The shape of a `mist_3d`

| Value | What it does |
| --- | --- |
| `MIST_3D_BOX` | A box |
| `MIST_3D_BALL` | A ball |

### mist_3d

Fog in one place

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `MIST_3D_BOX` | What the mist fills |
| `size` | `vector3` | `{ 4.0f , 2.0f , 4.0f }` | Width, height and depth in meters |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | What light becomes in it |
| `density` | `float` | `0.3f` | How much of the view a meter of it takes (0.0 to 100.0) |
| `soft` | `float` | `0.5f` | Meters inside its edge over which it thickens |
| `uneven` | `float` | `0.5f` | How far it breaks into puffs; 0 is even (0.0 to 1.0) |
| `puffs` | `float` | `1.5f` | Meters from one puff to the next (0.05 to 1000.0) |
| `drift` | `float` | `0.2f` | Meters a second the puffs move through it |

### surround_3d

A room that is lit by, and mirrors, what is inside it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector3` | `{ 10.0f , 4.0f , 10.0f }` | Width, height and depth in meters of the room it mirrors and lights; make it fit the walls |
| `soft` | `float` | `0.2f` | Meters past its edge over which it gives way to what is outside; keep it thinner than the walls |
| `strength` | `float` | `1.0f` | How far mirrors inside show the room in place of the sky (0.0 to 1.0) |
| `light` | `float` | `1.0f` | How far the room lights what is inside in place of the sky (0.0 to 1.0) |
| `bounces` | `uint32_t` | `2` | How often light goes on from wall to wall (0.0 to 8.0) |
| `live` | `bool` | `false` | Looks around again all the time, a sixth each frame, so moving things show; otherwise only when lights change |
| `picture` | `text` |  | A panorama to light and mirror with in place of a look around; its middle faces along the arrow |

### flat_mirror_3d

A flat surface that mirrors the scene before it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | Width and height in meters, times the entity's scale; it faces along its arrow |
| `strength` | `float` | `1.0f` | How far smooth surfaces on it show its picture in place of the sky and other reflections (0.0 to 1.0) |
| `away` | `float` | `3.0f` | Meters to what it mostly mirrors; ripples and bumps bend the picture as for things this far |
| `thick` | `float` | `0.01f` | Surfaces this many meters before or behind it still take its picture, and the picture leaves out what is this near; make it as high as waves |

### bake_3d

Light of a scene worked out ahead and kept in a file

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | Where the light is kept, in the game's folder; Bake light names it |
| `texels` | `float` | `8.0f` | Texels a meter of wall gets; twice as many take four times the memory and the time (0.25 to 128.0) |
| `samples` | `uint32_t` | `256` | Rays each texel looks along; more leave less grain (1.0 to 16384.0) |
| `bounces` | `uint32_t` | `6` | How often light goes on from thing to thing (1.0 to 32.0) |
| `widest` | `uint32_t` | `4096` | The most texels a picture of the light may be across (64.0 to 8192.0) |
| `strength` | `float` | `1.0f` | How bright the baked light is shown, 1 as it was worked out (0.0 to 8.0) |
| `pages` | `uint32_t` | `4` | The most pictures the light may take; a scene that needs more gets fewer texels a meter (1.0 to 16.0) |

### baked_3d

Something that never moves and holds baked light, or a lamp whose own light is baked

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `finer` | `float` | `1.0f` | Texels it gets beside the rest, 2 for twice as many a meter (0.0625 to 16.0) |
| `slot` | `int32_t` | `- 1` | Its place in the baked file, set by Bake light; -1 before (-1.0 to 0.0) |

### light_grid_3d

A box of points that keep baked light for what moves through it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector3` | `{ 10.0f , 4.0f , 10.0f }` | Width, height and depth in meters of the box whose baked light is kept for what moves; make it fit the room |
| `apart` | `float` | `1.0f` | Meters from one point to the next; half as many take eight times the time and memory (0.1 to 100.0) |

### finish_3d

The paint, wear and stickers of one item

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `paint` | `text` |  | The material painted over the one the mesh or model has |
| `wear` | `float` | `0.0f` | How much of the paint is gone, from 0 new to 1 bare (0.0 to 1.0) |
| `seed` | `int32_t` | `0` | Any number; another one places the paint and its specks another way |
| `detail` | `uint32_t` | `1024` | How many texels the finished pictures are across; twice as many take four times the memory (64.0 to 4096.0) |
| `sticker_rough` | `float` | `0.35f` | 0 for glossy stickers, 1 for paper ones (0.0 to 1.0) |
| `sticker_1` | `text` |  | A picture stuck over the paint |
| `place_1` | `vector4` | `{ 0.5f , 0.5f , 0.25f , 0.0f }` | Its middle across and down the item's picture, its size and its turn in degrees |
| `sticker_2` | `text` |  | A picture stuck over the paint |
| `place_2` | `vector4` | `{ 0.5f , 0.5f , 0.25f , 0.0f }` | Its middle across and down the item's picture, its size and its turn in degrees |
| `sticker_3` | `text` |  | A picture stuck over the paint |
| `place_3` | `vector4` | `{ 0.5f , 0.5f , 0.25f , 0.0f }` | Its middle across and down the item's picture, its size and its turn in degrees |
| `sticker_4` | `text` |  | A picture stuck over the paint |
| `place_4` | `vector4` | `{ 0.5f , 0.5f , 0.25f , 0.0f }` | Its middle across and down the item's picture, its size and its turn in degrees |
| `scrape` | `vector4` |  | How much of each of the four stickers is scraped off, from 0 to 1 |

## importing.h

### import_kind

What an importer makes from a file

| Value | What it does |
| --- | --- |
| `PICTURE` | A picture |
| `MODEL` | A model |
| `SOUND` | A sound |
| `DATA` | Bytes that the game reads itself |

### import_mesh

One mesh for `import_result.mesh`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `const char*` | `""` | Its name |
| `points` | `const vector3*` | `nullptr` | Its points |
| `normals` | `const vector3*` | `nullptr` | The way the surface faces at each point; left out, they are worked out |
| `uvs` | `const vector2*` | `nullptr` | The place in the picture for each point |
| `count` | `int32_t` | `0` | How many points there are |
| `corners` | `const uint32_t*` | `nullptr` | The points of each triangle, three at a time |
| `corner_count` | `int32_t` | `0` | How many corners there are |
| `material` | `const char*` | `""` | The material's name |
| `picture` | `const char*` | `""` | Its picture |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | Its color |
| `glow` | `vector3` |  | The light it gives off |
| `metal` | `float` | `0.0f` | How much it looks like metal, from 0 to 1 |
| `rough` | `float` | `0.5f` | How rough it looks, from 0 to 1 |
| `smooth` | `bool` | `false` | Whether left out normals are smoothed over the edges |

### import_words

Reads a text file word by word, from `import_source.words`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `line` | `int32_t` | `1` | The line it is in |

| Method | What it does |
| --- | --- |
| `bool next ( )` | Goes on to the next line that has words; no at the end |
| `bool done ( )` | Whether the line has no more words |
| `bool word ( import_word& out )` | Takes the next word |
| `bool is ( const char* wanted )` | Whether the next word is this one, and takes it |
| `bool number ( double& out )`<br>`bool number ( float& out )`<br>`bool number ( int32_t& out )`<br>`bool number ( vector2& out )`<br>`bool number ( vector3& out )`<br>`bool number ( vector4& out )` | Takes the next word as a number |

### import_source

The file an importer reads

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `const char*` | `""` | Its name |
| `bytes` | `const uint8_t*` | `nullptr` | What it holds |
| `size` | `int64_t` | `0` | How many bytes that is |

| Method | What it does |
| --- | --- |
| `import_words words ( )` | Reads it word by word |
| `bool read ( int64_t at, type& out )` | Copies a value from a place in the file; no when it would run past the end |

### import_result

What an importer makes

| Method | What it does |
| --- | --- |
| `void picture ( int32_t width, int32_t height, const uint8_t* pixels )`<br>`void picture ( int32_t width, int32_t height, const vector4* light )` | Gives a picture |
| `void mesh ( const import_mesh& one )` | Adds a mesh to the model |
| `void sound ( int32_t channels, int32_t rate, const float* samples, int64_t frames )` | Gives a sound |
| `void data ( const void* bytes, int64_t size )` | Gives bytes |
| `void fail ( const char* words, int32_t line )` | Stops, and tells why |

## input.h

### tick

The time of the tick that runs now

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `step` | `double` | `0.0` | How long a tick lasts, in seconds. Multiply speeds by it |
| `number` | `int64_t` | `0` | How many ticks the game has run |
| `rate` | `int32_t` | `60` | Ticks a second, as the project sets it |

### input_event

One change of the input inside a tick

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `action` | `uint32_t` | `0` | The action that changed, or `LATHE_INPUT_NO_ACTION` when only a stick or the aim moved |
| `down` | `uint32_t` | `0` | 1 when it was pressed, 0 when it was let go |
| `fraction` | `float` | `0.0f` | When in the tick it happened, from 0 to 1 |
| `move` | `vector2` |  | The move direction from then on |
| `aim` | `vector2` |  | The aim at that moment |

### input

What the first player does this tick

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `move` | `vector2` |  | The move direction: x to the right, y back, each from -1 to 1 |
| `look` | `vector2` |  | How far the view turned this tick |
| `axes` | `float [ LATHE_INPUT_AXES ]` | `{ }` | The project's other axes, in the order of its action file |
| `buttons` | `uint32_t` | `0` | The actions held when the tick ends, one bit each |
| `pressed` | `uint32_t` | `0` | The actions pressed during the tick, even if let go again |
| `aim` | `vector2` |  | Where the player looks, in radians: x turns right, y tilts up |
| `start_move` | `vector2` |  | The move direction when the tick began |
| `start_aim` | `vector2` |  | The aim when the tick began |
| `start_buttons` | `uint32_t` | `0` | The actions held when the tick began |
| `lost` | `uint32_t` | `0` | How many changes did not fit in `events` |
| `event_count` | `uint32_t` | `0` | How many changes the tick had |
| `events` | `input_event [ LATHE_INPUT_EVENTS ]` |  | The changes, in the order they happened |

| Method | What it does |
| --- | --- |
| `bool held ( uint32_t action )` | Whether an action is held when the tick ends |

### local_inputs

The input of each player on this computer

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `present` | `uint32_t` | `0` | A bit for each player who has joined on this computer |
| `players` | `input [ LATHE_LOCAL_PLAYERS ]` |  | Each player's input; the first is the same as `input` |

| Method | What it does |
| --- | --- |
| `bool joined ( int32_t player )` | Whether a player has joined |

### cursor_mode

What the mouse pointer does while the game plays

| Value | What it does |
| --- | --- |
| `CURSOR_AUTO` | Held when the mouse is bound to looking around, shown otherwise |
| `CURSOR_SHOWN` | Always shown, as for a menu |
| `CURSOR_HELD` | Always hidden and held in the window |

### cursor

Says whether the mouse pointer is shown. A system that runs with the picture sets it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `mode` | `uint32_t` | `CURSOR_AUTO` | Whether the mouse turns the view or moves the pointer. auto holds it while an action that mouse motion turns is on |

### input_mark

One press or change of direction that `input_past` remembers

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `ago` | `float` | `0.0f` | How many seconds ago it was |
| `pressed` | `uint32_t` | `0` | The actions pressed then |
| `way` | `uint32_t` | `5` | The direction then, as `input_way` gives it |

### input_past

Remembers a player's last presses and directions, for fighting moves and for presses that come a moment early

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `count` | `uint32_t` | `0` | How many it remembers now |
| `marks` | `input_mark [ LATHE_INPUT_MARKS ]` |  | What it remembers, oldest first |

| Method | What it does |
| --- | --- |
| `void note ( const given_input& given, double step, bool mirrored )` | Takes in this tick's input. Call it every tick |
| `bool pressed ( uint32_t action, float within )` | Whether an action was pressed within so many seconds. The press is then used up |
| `bool entered ( const char* motion, uint32_t action, float within, float pace, float charge )` | Whether a motion such as `236` was made and then the action pressed. Brackets, as in `[4]6`, mean held for `charge` seconds |

### scene_state

How far a scene beside the first is, from `commands.look_scene`

| Value | What it does |
| --- | --- |
| `SHUT` | Not asked for |
| `COMING` | Being placed, and still switched off |
| `OPEN` | Complete and switched on |

### control

One action's state, from `controls.read`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `x` | `float` | `0.0f` | Its value, or how far right a stick is |
| `y` | `float` | `0.0f` | How far a stick is on its other axis |
| `held` | `bool` | `false` | Whether it is held |
| `pressed` | `bool` | `false` | Whether it was pressed since the last picture |

### pad_button

The buttons of a gamepad, by where they are and not by what is printed on them

| Value | What it does |
| --- | --- |
| `PAD_SOUTH` | The lower of the four buttons on the right: A on Xbox, cross on PlayStation |
| `PAD_EAST` | The right one: B, circle |
| `PAD_WEST` | The left one: X, square |
| `PAD_NORTH` | The upper one: Y, triangle |
| `PAD_LEFT_SHOULDER` | The left shoulder button |
| `PAD_RIGHT_SHOULDER` | The right shoulder button |
| `PAD_LEFT_TRIGGER` | The left trigger, once it is pulled far enough |
| `PAD_RIGHT_TRIGGER` | The right trigger, once it is pulled far enough |
| `PAD_SELECT` | The small button left of the middle |
| `PAD_START` | The small button right of the middle |
| `PAD_HOME` | The button with the maker's logo |
| `PAD_LEFT_STICK` | The left stick, pressed down |
| `PAD_RIGHT_STICK` | The right stick, pressed down |
| `PAD_UP` | Up on the direction pad |
| `PAD_DOWN` | Down on the direction pad |
| `PAD_LEFT` | Left on the direction pad |
| `PAD_RIGHT` | Right on the direction pad |
| `PAD_TOUCHPAD` | The touchpad, pressed down |
| `PAD_SHARE` | The share or capture button |
| `PAD_MUTE` | The button that turns the microphone off |
| `PAD_PADDLE_1` | The first paddle on the back |
| `PAD_PADDLE_2` | The second paddle |
| `PAD_PADDLE_3` | The third paddle |
| `PAD_PADDLE_4` | The fourth paddle |
| `PAD_EXTRA` | The first of the buttons without a place of their own, as on joysticks and wheels |

### pad_axis

What moves by degrees on a gamepad, wheel or joystick, for `pad_look.axes`

| Value | What it does |
| --- | --- |
| `PAD_AXIS_LEFT_X` | The left stick, across |
| `PAD_AXIS_LEFT_Y` | The left stick, up and down |
| `PAD_AXIS_RIGHT_X` | The right stick, across |
| `PAD_AXIS_RIGHT_Y` | The right stick, up and down |
| `PAD_AXIS_LEFT_TRIGGER` | The left trigger |
| `PAD_AXIS_RIGHT_TRIGGER` | The right trigger |
| `PAD_AXIS_STEER` | A steering wheel |
| `PAD_AXIS_THROTTLE` | The throttle |
| `PAD_AXIS_BRAKE` | The brake pedal |
| `PAD_AXIS_CLUTCH` | The clutch pedal |
| `PAD_AXIS_TWIST` | A joystick turned about itself |
| `PAD_AXIS_SLIDER` | A slider |
| `PAD_AXES` | How many there are |

### pad_make

The kind of gamepad, for showing the right button pictures

| Value | What it does |
| --- | --- |
| `PAD_PLAIN` | Any other |
| `PAD_XBOX` | Xbox |
| `PAD_DUALSHOCK` | PlayStation 4 |
| `PAD_DUALSENSE` | PlayStation 5 |
| `PAD_SWITCH` | Nintendo Switch Pro |
| `PAD_JOYCON_LEFT` | The left Joy-Con |
| `PAD_JOYCON_RIGHT` | The right Joy-Con |

### pad_finger

A finger on a gamepad's touchpad

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `down` | `bool` | `false` | Whether it touches |
| `number` | `int32_t` | `0` | Tells one touch from the next |
| `at` | `vector2` |  | Where, from 0, 0 at the top left to 1, 1 |

### pad_look

Everything one gamepad reports, from `controls.pad`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `connected` | `bool` | `false` | Whether there is one |
| `charging` | `bool` | `false` | Whether its battery is charging |
| `make` | `pad_make` | `PAD_PLAIN` | What kind it is |
| `buttons` | `uint64_t` | `0` | Its buttons, one bit each in the order of `pad_button` |
| `axes` | `float [ PAD_AXES ]` | `{ }` | Its sticks and triggers, in the order of `pad_axis` |
| `turn` | `vector3` |  | How it turns, in radians a second: about the axis to the right, up and toward the player |
| `push` | `vector3` |  | How it is pushed, in meters a second squared, on the same axes |
| `fingers` | `pad_finger [ 2 ]` |  | Up to two fingers on its touchpad |
| `battery` | `float` | `- 1.0f` | How full its battery is, from 0 to 1; -1 when it does not say |

| Method | What it does |
| --- | --- |
| `bool down ( uint32_t button )` | Whether a button is held |

### screen_finger

A finger on a touch screen

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `number` | `uint32_t` | `0` | Tells this touch from others for as long as it lasts |
| `pressure` | `float` | `0.0f` | How hard it presses, from 0 to 1 |
| `at` | `vector2` |  | Where it is, in pixels of the picture |
| `from` | `vector2` |  | Where it first touched, in pixels |

### screen_pen

A pen on the screen

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `present` | `bool` | `false` | Whether a pen is near the screen |
| `down` | `bool` | `false` | Whether it touches |
| `button` | `bool` | `false` | Whether the button on its side is held |
| `eraser` | `bool` | `false` | Whether its eraser end is used |
| `pressure` | `float` | `0.0f` | How hard it presses, from 0 to 1 |
| `twist` | `float` | `0.0f` | How it is turned about itself, in degrees |
| `at` | `vector2` |  | Where it is, in pixels of the picture |
| `lean` | `vector2` |  | How it leans, across and along |

### screen_look

What touches the screen, from `controls.screen`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `touched` | `bool` | `false` | Whether a finger or pen was used last, and not a mouse |
| `count` | `uint32_t` | `0` | How many fingers there are |
| `fingers` | `screen_finger [ LATHE_FINGERS ]` |  | The fingers |
| `pen` | `screen_pen` |  | The pen |

### phone_answer

Whether a phone tells the game where it is

| Value | What it does |
| --- | --- |
| `PHONE_NONE` | It has nothing to say: the game is not played from a page |
| `PHONE_ASKING` | The player is being asked, or the phone has not answered yet |
| `PHONE_REFUSED` | The player or the browser said no |
| `PHONE_KNOWN` | It answered, and the numbers beside this one count |

### phone_place

Where a phone is, from `controls.place`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `answer` | `phone_answer` | `PHONE_NONE` | Whether the rest counts |
| `latitude` | `double` | `0.0` | Degrees north |
| `longitude` | `double` | `0.0` | Degrees east |
| `within` | `float` | `0.0f` | How exact it is, in meters |
| `height` | `float` | `0.0f` | Height above the sea, in meters |
| `age` | `float` | `0.0f` | How old the reading is, in seconds |

### phone_heading

Which way a phone points, from `controls.heading`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `answer` | `phone_answer` | `PHONE_NONE` | Whether the rest counts |
| `degrees` | `float` | `0.0f` | Degrees clockwise from north |

### trigger_feel

How a gamepad's trigger resists the finger

| Value | What it does |
| --- | --- |
| `TRIGGER_LOOSE` | Not at all |
| `TRIGGER_STIFF` | Evenly between two points |
| `TRIGGER_SNAP` | Between two points, and then gives way, like a gun |
| `TRIGGER_BUZZ` | It shakes between two points |

### pad_trigger

What `controls.trigger` sets

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `right` | `bool` | `true` | The right trigger, or the left |
| `feel` | `trigger_feel` | `TRIGGER_LOOSE` | How it resists |
| `from` | `float` | `0.0f` | Where that begins, from 0 to 1 of the way in |
| `to` | `float` | `1.0f` | Where that ends |
| `strength` | `float` | `1.0f` | How strongly, from 0 to 1 |
| `rate` | `float` | `30.0f` | For a buzz, how many times a second |
| `pad` | `int32_t` | `- 1` | Which gamepad; -1 is the one played with last |

### pad_force

What `controls.force` sets on a wheel or joystick

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `push` | `float` | `0.0f` | A steady push, from -1 for left to 1 for right |
| `center` | `float` | `0.0f` | How strongly it goes back to the middle, from 0 to 1 |
| `drag` | `float` | `0.0f` | How heavily it turns, from 0 to 1 |
| `pad` | `int32_t` | `- 1` | Which device; -1 is the one played with last |

## interface.h

### ui

A parameter of a system that draws: menus and other interface. Call it each frame with what should be there

| Method | What it does |
| --- | --- |
| `void panel ( const char* key, int32_t index )` | Opens a padded panel with round corners; its children go below each other. `end` closes it |
| `void row ( const char* key, int32_t index )` | Opens a row. `end` closes it |
| `void column ( const char* key, int32_t index )` | Opens a column. `end` closes it |
| `void grid ( const char* key, float cell_width, float cell_height, int32_t index )` | Opens a grid of cells of one size that wrap to the width |
| `void scroller ( const char* key, int32_t index )` | Opens a column that scrolls and cuts off what does not fit |
| `bool tip ( const char* words )` | Shows words beside the widget added last once the pointer or the focus rests on it |
| `bool tip_panel ( const char* key )` | Opens a tip that holds any widgets; close it with `end` when this says true |
| `bool menu ( const char* key, bool open )` | Opens a menu for the widget added last, on a right click, a long touch or the menu action, or at once with `open`; close it with `end` when this says true |
| `bool drag ( const char* group, int32_t value )` | Lets the widget added last be dragged, with a value of the game's; true while it is |
| `bool drop ( const char* group, int32_t& value, bool* over )` | Lets the widget added last take what is dragged in that group; true once, with its value, when it is let go there |
| `bool dragged ( const char* group, int32_t& value )` | Opens a holder at the pointer while something of that group is dragged; close it with `end` when this says true |
| `bool find ( entity of, vector3 lift, ui_spot& out, entity camera )`<br>`bool find ( vector3d place, ui_spot& out, entity camera )` | Where a place or an entity is on the screen |
| `bool marker ( const char* key, const ui_spot& spot, bool edge, int32_t index, bool* outside )`<br>`bool marker ( const char* key, entity of, vector3 lift, bool edge, int32_t index, bool* outside )` | Opens a holder that stays above an entity or a place in the world; close it with `end` when this says true |
| `bool prompt ( const char* action, float size, int32_t index )` | Shows the key or button of an action, for the device in use |
| `const char* prompt_words ( const char* action )` | The name of the key or button of an action, for the device in use |
| `ui_device device ( )` | The device the player used last |
| `const char* page ( const char* file, entity about, int32_t* index, const char* given )` | Shows a page file with the values of an entity, and says which of its buttons was clicked |
| `bool list ( const char* key, int32_t count, float row_height, int32_t& first, int32_t& last, int32_t index )` | Opens a list that may hold very many rows of one height, and says which of them to add: `first` up to, not including, `last`. Close it with `end` |
| `bool tiles ( const char* key, int32_t count, int32_t across, float cell_height, int32_t& first, int32_t& last, int32_t index )` | The same with `across` cells side by side |
| `void end ( )` | Closes the container opened last |
| `void space ( float weight, int32_t index )` | Empty room that takes a share of what is left |
| `void label ( const char* words, int32_t index, const char* key )` | Text |
| `const char* rich ( const char* words, int32_t index, const char* key )` | Shows text with styles, pictures, keys and links inside it; the name of the link that was clicked, or nothing |
| `void flow ( const char* key, int32_t index )` | Opens a holder that puts its children side by side and goes on in a new line when one does not fit. `end` closes it |
| `bool button ( const char* words, int32_t index, const char* key )` | A button; yes on the frame it is clicked |
| `bool check ( const char* words, bool& value, int32_t index, const char* key )` | A box to tick, with its words; yes when `value` changed |
| `bool slider ( const char* key, float& value, float least, float most, int32_t index )` | A slider; yes when `value` changed |
| `bool field ( const char* key, char* text, int32_t size, int32_t index )` | A text field of one line; yes when Enter or a click elsewhere ends the typing |
| `void picture ( const char* path, float width, float height, int32_t index )` | A picture from the game's folder |
| `void progress ( const char* key, float amount, int32_t index )` | A bar filled from 0 to 1 |
| `bool control ( const char* action, bool pad, int32_t index )` | A button that shows what an action is bound to and, once clicked, takes the next key or button pressed |
| `void controls ( const char* key )` | A list of every action with its controls, and a button that brings back the game's own |
| `bool thumb_stick ( const char* action, float size, int32_t index )` | A round stick on a touch screen that works an action |
| `bool thumb_button ( const char* action, const char* words, float size, int32_t index )` | A round button on a touch screen that works an action |
| `void controls_reset ( const char* action )` | Brings back the game's own controls, for one action or for all |
| `void anchor ( ui_anchor where, float dx, float dy )` | Pins the next item to a corner, an edge or the center of its parent |
| `void anchor_at ( float x, float y, float dx, float dy )` | Pins the next item to a place in its parent, from 0, 0 at the top left to 1, 1 |
| `void stretch ( bool across, bool down )` | Stretches a pinned item across its parent |
| `void bleed ( )` | Pins to the whole screen, past the safe area, for backgrounds |
| `void enabled ( bool on )` | Whether the next item can be used, or is shown dimmed |
| `void text_size ( float times )` | How many times as large the player wants every text, from 0.5 to 3. It counts from the next frame until it is set again |
| `void color_vision ( ui_vision kind, float strength )` | Shifts the colors of the whole picture so that a player with weak color vision can tell them apart, from 0, not at all, to 1. It stays until it is set again |
| `void captions ( ui_captions shown )` | Which captions the player wants to see: none, speech or all. It stays until it is set again |
| `bool style ( const char* name )` | Gives the next item a class of the style file |
| `bool screen ( const char* name, int32_t index )` | Yes while this screen is open; then add what is on it and call `end` |
| `void push ( const char* name )` | Opens a screen on top of the others, from the next frame |
| `void pop ( )` | Closes the screen on top |
| `bool top ( const char* name )` | Whether this screen is on top |
| `bool back ( )` | Whether back was pressed this frame |
| `int32_t depth ( )` | How many screens are open |
| `const char* say ( const char* key )`<br>`const char* say ( const char* key, ui_argument a )`<br>`const char* say ( const char* key, ui_argument a, ui_argument b )`<br>`const char* say ( const char* key, ui_argument a, ui_argument b, ui_argument c )` | A text in the player's language, with up to three numbers or words filled in |
| `const char* plural ( const char* key, int64_t amount )`<br>`const char* plural ( const char* key, int64_t amount, ui_argument b )` | A text that changes with a count, by the rules of the player's language |
| `const char* language ( const char* code )` | The player's language, or picks another by its code |
| `const char* capitals ( const char* words )` | A text in capitals, by the rules of the player's language |
| `const char* small_letters ( const char* words )` | A text in small letters, by the rules of the player's language |
| `int32_t order ( const char* a, const char* b )` | Below 0 when the first text sorts before the second in the player's language, above 0 when after |
| `void columns ( const char* key, int32_t count, float cell_height, int32_t index )` | Opens a grid with this many columns. Cells are square when `cell_height` is 0 |
| `void size ( float width, float height )` | Gives the next item a fixed size; 0 fits that side to its content |
| `void grow ( float weight )` | Lets the next item take a share of the room left |
| `void align ( ui_align how )` | How the next container lines up its children |
| `void gap ( float amount )` | The space between the next container's children |
| `void padding ( float amount )` | The space inside the next container's edges |
| `bool press ( const char* action )` | Whether an action was pressed this frame, for menus |

## keeping.h

### file_data

What is in a file, from `assets.read`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `bytes` | `const uint8_t*` | `nullptr` | Its bytes |
| `size` | `int64_t` | `0` | How many there are |

| Method | What it does |
| --- | --- |
| `bool valid ( )` | Whether the file was there |
| `const char* text ( )` | The same as text that ends with a zero |

### tagged

The entities with a tag, from `tags.all`, for a `for` loop

### tags

A parameter of any system: finds entities by the project's tags

| Method | What it does |
| --- | --- |
| `bool has ( entity which, const char* name )` | Whether an entity has a tag |
| `tagged all ( const char* name )` | Every entity with a tag |
| `entity first ( const char* name )` | The first entity with a tag, or none |
| `int32_t count ( const char* name )` | How many entities have a tag |

### kept_items

The items of a component's list, for a `for` loop

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `first` | `type*` | `nullptr` | The first item |
| `size` | `int32_t` | `0` | How many there are |

| Method | What it does |
| --- | --- |
| `int32_t count ( )` | How many there are |
| `bool empty ( )` | Whether there are none |

### kept

A parameter of a system: reads and changes the text, lists and maps in components right away

| Method | What it does |
| --- | --- |
| `const char* words ( const text& which )` | The letters of a text |
| `bool write ( text& which, const char* letters )` | Gives a text new letters |
| `kept_items < const type > items ( const buffer < type >& which )`<br>`kept_items < const map_entry < kind, held > > items ( const map < kind, held >& which )` | The items of a list, to read |
| `int32_t count ( const buffer < type >& which )`<br>`int32_t count ( const map < kind, held >& which )` | How many items a list or a map has |
| `kept_items < type > change ( buffer < type >& which )` | The items of a list, to change in place |
| `kept_items < type > resize ( buffer < type >& which, int32_t count )` | Makes a list longer or shorter, and gives its items to fill in |
| `bool insert ( buffer < type >& which, int32_t index, const type& value )` | Puts an item in front of the one at this place |
| `bool add ( buffer < type >& which, const type& value )` | Puts an item at the end |
| `bool remove ( buffer < type >& which, int32_t index )`<br>`bool remove ( map < kind, held >& which, const map_given::plain < kind >& key )` | Takes out the item at this place, or under this key |
| `void clear ( buffer < type >& which )`<br>`void clear ( map < kind, held >& which )` | Takes out everything |
| `int32_t place ( const map < kind, held >& which, const map_given::plain < kind >& key )` | Where in a map a key is, or where it would go. `has` says whether it is there |
| `const held* find ( const map < kind, held >& which, const map_given::plain < kind >& key )` | What a map keeps under a key, or `nullptr` |
| `bool has ( const map < kind, held >& which, const map_given::plain < kind >& key )` | Whether a map has a key |
| `bool set ( map < kind, held >& which, const map_given::plain < kind >& key, const map_given::plain < held >& value )` | Keeps a value under a key |

## links.h

### web

A parameter of any system but a drawing one: asks web servers

| Method | What it does |
| --- | --- |
| `int32_t ask ( const web_request& request )` | Sends a request and gives its number |
| `int32_t get ( const char* address )` | Asks for an address and gives the request's number |
| `web_answer look ( int32_t number )` | What came back for a request so far |
| `bool say ( int32_t number, const char* words )` | Sends text over an open connection |
| `bool send ( int32_t number, const void* bytes, int64_t size )` | Sends bytes over an open connection |
| `bool hear ( int32_t number, web_answer& out )` | Takes the next message of a connection; no when there is none |
| `void end ( int32_t number )` | Ends a request or connection and forgets its number |

### seats

A parameter of any system but a drawing one: what each player of a network game may do

| Method | What it does |
| --- | --- |
| `bool allowed ( int32_t slot, const char* right )` | Whether a player has a right |
| `void allow ( int32_t slot, const char* right, bool on )` | Gives a player a right, or takes it away |
| `void remove ( int32_t slot )` | Removes a player from the game |
| `void voice ( int32_t slot, uint32_t talks, uint32_t hears )` | Which voice groups a player talks in and hears, one bit each |

## loading.h

### family

A parameter of any system: an entity's parent and children

| Method | What it does |
| --- | --- |
| `entity parent ( entity which )` | The entity it is under, or none |
| `family_facts children ( entity which )` | The entities right under it |
| `entity top ( entity which )` | The entity at the top, with no parent of its own |
| `placed where ( entity which )` | Where it is in the world, with everything above it counted |

### assets

A parameter of any system: finds, loads and reads the game's files

| Method | What it does |
| --- | --- |
| `asset find ( const char* path )` | The link to a file by its path; not valid when the game does not have it |
| `const char* path ( asset which )` | The path of a file |
| `asset_state load ( asset which )` | Asks for a file ahead of time and gives its state at once. Asking every tick is fine |
| `file_data read ( asset which )` | What is in a file. The first call waits for the disk |
| `void drop ( asset which )` | Says a loaded file is no longer needed |
| `asset_state state ( asset which )` | How far a file has come, without asking for it |
| `bool ready ( asset which )` | Whether a file is loaded |
| `int32_t left ( )` | How many files the game asked for are still loading |

### parts

A parameter of any system, for a game shipped in parts

| Method | What it does |
| --- | --- |
| `part_state fetch ( const char* name )` | Gets a part from the web. Calling it every frame is fine |
| `part_state state ( const char* name )` | How far a part has come, without asking for it |
| `bool ready ( const char* name )` | Whether a part is here |
| `void stop ( const char* name )` | Stops a download and keeps what it has, or lets a failed one be tried again |
| `int64_t size ( const char* name )` | A part's size, in bytes |
| `int64_t got ( const char* name )` | How many bytes of it are here |
| `float share ( const char* name )` | How much of it is here, from 0 to 1 |

## logging.h

### report

A parameter of any system: writes to the log. `{}` in the words is filled with the values that follow

| Method | What it does |
| --- | --- |
| `void say ( report_level level, const char* words, const kinds&  )` | Writes a line of the given level |
| `void detail ( const char* words, const kinds&  )` | Writes a detail |
| `void note ( const char* words, const kinds&  )` | Writes a note |
| `void warning ( const char* words, const kinds&  )` | Writes a warning |
| `void fault ( const char* words, const kinds&  )` | Writes a fault |
| `bool check ( bool held, const report_spot& words, const kinds&  )` | Says whether something holds, and writes a fault with its file and line when it does not |

## math.h

### sqrt

```cpp
float sqrt ( float value )
```

The square root

### abs

```cpp
float abs ( float value )
```

The number without its sign

### min

```cpp
float min ( float a, float b )
```

The smaller of two numbers

### max

```cpp
float max ( float a, float b )
```

The larger of two numbers

### min

```cpp
int32_t min ( int32_t a, int32_t b )
```

The smaller of two numbers

### max

```cpp
int32_t max ( int32_t a, int32_t b )
```

The larger of two numbers

### clamp

```cpp
float clamp ( float value, float low, float high )
```

The number, held between `low` and `high`

### sin

```cpp
float sin ( float value )
```

The sine of an angle in radians, the same bits on every computer

### cos

```cpp
float cos ( float value )
```

The cosine of an angle in radians, the same bits on every computer

### atan2

```cpp
float atan2 ( float y, float x )
```

The angle of a direction in radians, from its y and x

### turn_between

```cpp
float turn_between ( float from, float to )
```

The shortest way to turn from one angle to another, in radians and with its sign

### curve_level

```cpp
float curve_level ( const curve& from, float at )
```

The height of a `curve` at a place along it

### gradient_color

```cpp
vector4 gradient_color ( const gradient& from, float at )
```

The color of a `gradient` at a place along it

## navigation.h

### nav_mesh_3d_from

What a `nav_mesh_3d` is made from

| Value | What it does |
| --- | --- |
| `NAV_MESH_3D_SCENE` | The whole scene |
| `NAV_MESH_3D_CHILDREN` | Only the entities under it |
| `NAV_MESH_3D_STILL` | Only the entities marked as still |

### nav_mesh_3d

The ground that `nav_agent_3d` entities can walk on, built from the scene by itself

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `agent_radius` | `float` | `0.4f` | Meters kept clear of walls and drops (0.0 to 50.0) |
| `agent_height` | `float` | `2.0f` | Meters of room an agent needs above the ground (0.0 to 100.0) |
| `climb` | `float` | `0.4f` | The highest step an agent walks up or down, in meters (0.0 to 50.0) |
| `slope` | `float` | `45.0f` | The steepest ground that is walkable, in degrees (0.0 to 89.0) |
| `cell_size` | `float` | `0.2f` | The size of the voxels, in meters; smaller follows shapes more closely and builds slower (0.01 to 10.0) |
| `tile_cells` | `int32_t` | `64` | Cells across each square tile of the mesh (8.0 to 1024.0) |
| `from` | `uint32_t` | `NAV_MESH_3D_SCENE` | The whole scene, only the entities under this one, or only those marked as still |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the collider layers that count |
| `around` | `float` | `0.0f` | Builds only the ground this near to agents, in meters; 0 builds all of it |
| `a_tick` | `int32_t` | `4` | How many new tiles are built a tick at most with around; the tiles agents stand on are always built at once |

### nav_way

How an agent crosses a link

| Value | What it does |
| --- | --- |
| `NAV_WAY_WALK` | In a straight line |
| `NAV_WAY_JUMP` | In an arc |
| `NAV_WAY_DROP` | Over the edge and down |
| `NAV_WAY_CLIMB` | Up the wall and over the edge |

### nav_leap

One kind of jump that a navigation mesh looks for

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `way` | `uint32_t` | `NAV_WAY_WALK` | Jump, drop or climb; walk switches this kind off |
| `across` | `float` | `2.0f` | How far it goes over the ground at most, in meters, beyond the agent's own width (0.0 to 100.0) |
| `up` | `float` | `1.0f` | How far up it goes at most, in meters (0.0 to 100.0) |
| `down` | `float` | `1.0f` | How far down it goes at most, in meters (0.0 to 100.0) |
| `every` | `float` | `1.0f` | How far apart it looks for them along an edge, in meters (0.1 to 100.0) |
| `cost` | `float` | `1.0f` | How many times its length it costs to cross |

### nav_leaps_3d

Beside a `nav_mesh_3d`, finds the places where agents can jump, drop or climb

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kinds` | `nav_leap [ LATHE_NAV_LEAPS ]` | `{ { NAV_WAY_JUMP , 2.0f , 0.5f , 1.5f , 1.0f , 1.5f } , { NAV_WAY_DROP , 0.6f , 0.0f , 4.0f , 1.0f , 1.5f } , { } , { } }` | Up to four kinds of jump that it looks for at the edges of the mesh |

### nav_agent_3d_state

How far an agent has come

| Value | What it does |
| --- | --- |
| `NAV_AGENT_IDLE` | It has nowhere to go |
| `NAV_AGENT_MOVING` | It is on its way |
| `NAV_AGENT_ARRIVED` | It is there |
| `NAV_AGENT_BLOCKED` | There is no way there |

### nav_agent_3d

Walks to a target over a `nav_mesh_3d`, around what is in the way

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `vector3` |  | Where to go, in world space |
| `going` | `bool` | `false` | On walks to the target, off slows to a stop |
| `face` | `bool` | `true` | Turns the entity the way it walks |
| `more` | `bool` | `false` | Whether `path` ends on the way to a far target, with the rest still to be planned |
| `speed` | `float` | `3.5f` | Meters a second at most |
| `acceleration` | `float` | `8.0f` | Meters a second per second; 0 walks at full speed at once |
| `radius` | `float` | `0.4f` | The agent's radius, for keeping agents apart |
| `height` | `float` | `2.0f` | The agent's height, for keeping agents apart |
| `stopping` | `float` | `0.1f` | How far short of the target it stops, in meters |
| `lift` | `float` | `0.0f` | How far above its feet the entity's position is, in meters |
| `ahead` | `float` | `0.0f` | How many seconds ahead it looks to walk around other agents; 0 only keeps them apart |
| `room` | `float` | `0.1f` | The room it leaves between itself and agents it walks around, in meters |
| `state` | `uint32_t` | `NAV_AGENT_IDLE` | How far it has come, one of `nav_agent_3d_state` |
| `corner` | `int32_t` | `0` | Which corner of its path it walks to next |
| `velocity` | `vector3` |  | How it moved on the last tick |
| `planned` | `vector3` |  | The target its path was planned for |
| `mesh` | `entity` |  | The navigation mesh to walk; none walks the one made for its size |
| `leap` | `uint32_t` | `NAV_WAY_WALK` | How it crosses a link right now, one of `nav_way`; `NAV_WAY_WALK` while it is on the ground |
| `path` | `buffer < vector3 >` |  | The corners of its path |

### nav_flyer_3d

Flies to a target through the air, around the colliders in the way

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `vector3` |  | Where to go, in world space |
| `going` | `bool` | `false` | On flies to the target, off slows to a stop |
| `face` | `bool` | `true` | Turns the entity the way it flies |
| `speed` | `float` | `6.0f` | Meters a second at most |
| `acceleration` | `float` | `12.0f` | Meters a second per second; 0 turns and stops at once |
| `radius` | `float` | `0.4f` | The room it needs around it, in meters |
| `stopping` | `float` | `0.1f` | How far short of the target it stops, in meters |
| `cell` | `float` | `1.0f` | How far apart the points are that it looks for a way through, in meters |
| `reach` | `float` | `20.0f` | How far out of the straight way it looks for one, in meters |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | The collider layers it flies around |
| `state` | `uint32_t` | `NAV_AGENT_IDLE` | How far it has come, one of `nav_agent_3d_state` |
| `corner` | `int32_t` | `0` | Which corner of its path it flies to next |
| `wait` | `float` | `0.0f` | Seconds until it looks at its path again |
| `velocity` | `vector3` |  | How it moved on the last tick |
| `planned` | `vector3` |  | The target its path was planned for |
| `path` | `buffer < vector3 >` |  | The corners of its path |

### nav_agent_2d

Walks to a target over a tile map, around what is in the way

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `vector2` |  | Where to go, in world space |
| `going` | `bool` | `false` | On walks to the target, off slows to a stop |
| `face` | `bool` | `false` | Turns the entity so its right side points the way it walks |
| `diagonal` | `bool` | `true` | Also steps from corner to corner on square and diamond maps, never past a wall's corner |
| `speed` | `float` | `4.0f` | Units a second at most (0.0 to 100000.0) |
| `acceleration` | `float` | `0.0f` | Units a second per second; 0 walks at full speed at once (0.0 to 100000.0) |
| `stopping` | `float` | `0.05f` | How far short of the target it stops, in units (0.0 to 100000.0) |
| `state` | `uint32_t` | `NAV_AGENT_IDLE` | How far it has come, one of `nav_agent_3d_state` |
| `corner` | `int32_t` | `0` | Which point of its path it walks to next |
| `velocity` | `vector2` |  | How it moved on the last tick |
| `planned` | `vector2` |  | The target its path was planned for |
| `map` | `entity` |  | The tile map to walk; none walks the first solid one. On a solid map the open cells are the ground, on another the cells with a tile |
| `path` | `buffer < vector2 >` |  | The points of its path |

### nav_area_3d

A box of the ground that is slower to cross, or closed

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | Its size, in meters |
| `cost` | `float` | `2.0f` | How many times as much its ground costs to cross |
| `blocked` | `bool` | `false` | Takes its ground out of the mesh |
| `kind` | `uint32_t` | `0` | What kind of ground it is, so agents with a nav_costs_3d can weigh it for themselves (0.0 to 15.0) |

### nav_costs_3d

What each kind of ground costs one agent, on top of what it costs everyone

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `leaps` | `float [ LATHE_NAV_LEAPS ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The same for each kind of jump in the mesh's nav_leaps_3d; 0 for one it cannot do |
| `costs` | `float [ LATHE_NAV_KINDS ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f , 1.0f }` | How many times as much each kind of ground costs it; 0 closes that kind to it |

| Method | What it does |
| --- | --- |
| `void set ( int32_t kind, float cost )` | Sets what a kind costs it |
| `void close ( int32_t kind )` | Closes a kind of ground to it |

### nav_link_3d

Joins two places the mesh does not, for a jump or a drop

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `end` | `vector3` | `{ 0.0f , 0.0f , 2.0f }` | The other end, from its entity |
| `cost` | `float` | `1.0f` | How many times its length it costs to cross |
| `both_ways` | `bool` | `true` | Whether it can be crossed from both ends |
| `way` | `uint32_t` | `NAV_WAY_WALK` | In a straight line, in an arc, over an edge and down, or up and over it |

### mind_answer

How an act went

| Value | What it does |
| --- | --- |
| `MIND_RUNNING` | It still goes on |
| `MIND_DONE` | It went well |
| `MIND_FAILED` | It did not work out |

### nav_spot

A place that one character at a time can take, such as cover, a chair or a post

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `text` |  | What kind of place it is, such as cover; a take step of a mind asks for one by this word |
| `radius` | `float` | `0.6f` | How big the place is, in meters, for the mark in the scene view (0.0 to 100.0) |
| `rest` | `float` | `0.0f` | Seconds it stays closed after its holder leaves |
| `left` | `float` | `0.0f` | Seconds until it can be taken again |
| `open` | `bool` | `true` | On can be taken |
| `holder` | `entity` |  | Who has it now |

| Method | What it does |
| --- | --- |
| `bool free ( )` | Whether it can be taken right now |
| `bool take ( entity who )` | Gives the place to an entity; false when another has it or it is closed |
| `void leave ( )` | Gives the place back, which starts its rest |

### sense_how

How something was noticed

| Value | What it does |
| --- | --- |
| `SENSE_NOTHING` | Not at all |
| `SENSE_SEEN` | It is in sight |
| `SENSE_HEARD` | Only its noise was heard |
| `SENSE_REMEMBERED` | It is out of sight and hearing, but not forgotten |

### sensed

Something the senses of an entity know about

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | Who it is; empty for a noise that nobody made |
| `place` | `vector3` |  | Where it was noticed last, in world space |
| `how` | `uint32_t` | `SENSE_NOTHING` | How it is noticed now, one of `sense_how` |
| `since` | `float` | `0.0f` | Seconds since it was last seen or heard |
| `seconds` | `float` | `0.0f` | How many seconds it has been in sight without a break |

### senses

Lets an entity see and hear what carries `noticed`, and remember where it was

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `on` | `bool` | `true` | On sees and hears |
| `leads` | `bool` | `true` | Points the mind of this entity at what is noticed |
| `flat` | `bool` | `false` | For a 2D game: looks along its own right, in the plane of the picture |
| `sight` | `float` | `20.0f` | How far it sees, in meters |
| `angle` | `float` | `2.0943951f` | How wide it sees, in radians from edge to edge (0.0 to 6.2831853) |
| `around` | `float` | `1.5f` | Notices anything this near, also behind its back, in meters |
| `hearing` | `float` | `1.0f` | 1 hears a noise as far as its range says, 2 twice as far, 0 is deaf |
| `memory` | `float` | `10.0f` | Seconds until it forgets what it no longer notices |
| `height` | `float` | `1.6f` | How high its eyes are above its place, in meters |
| `every` | `float` | `0.2f` | Seconds between two looks (0.0 to 60.0) |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the collider layers that block its sight |
| `groups` | `uint32_t` | `0xFFFFFFFFu` | A mask of the groups of noticed it cares about |
| `how` | `uint32_t` | `SENSE_NOTHING` | How the most pressing one is noticed, one of `sense_how` |
| `who` | `entity` |  | The most pressing one: the nearest in sight, then the newest heard or remembered |
| `place` | `vector3` |  | Where that one was noticed last, in world space |
| `since` | `float` | `0.0f` | Seconds since that one was last seen or heard |
| `known` | `buffer < sensed >` |  | All it knows about, up to 16 |

### noticed

Lets `senses` see and hear an entity

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `groups` | `uint32_t` | `1` | A mask of the groups it belongs to, such as 1 for players |
| `height` | `float` | `1.0f` | How high above its place it is looked at, in meters |
| `ease` | `float` | `1.0f` | 1 is seen as far as the eye reaches, 0.5 half as far, 0 never |

### noise_made

A noise that `senses` in range hear, sent by game code

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `place` | `vector3` |  | Where it is, in world space |
| `range` | `float` | `15.0f` | How far it is heard, in meters |
| `who` | `entity` |  | Who made it, or empty |
| `groups` | `uint32_t` | `1` | The groups it belongs to, as a mask |

### mind

Lets an entity decide what to do by the steps of a mind file, and hands the acts it picks to the game's code

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The mind file in the game's folder, such as guard.mind |
| `thinking` | `bool` | `true` | On thinks; off stops at the act it is on |
| `every` | `float` | `0.1f` | Seconds between thoughts; 0 thinks on every tick. An answer from game code is thought about at once (0.0 to 60.0) |
| `waited` | `float` | `0.0f` | The seconds since the last thought |
| `acts` | `uint32_t [ 4 ]` | `{ }` | What it is doing now, as event_key of the names |
| `answers` | `uint32_t [ 4 ]` | `{ }` | How each act went, as a `mind_answer` |
| `times` | `float [ 4 ]` | `{ }` | How many seconds each act has gone on |
| `goal` | `vector3` |  | Where go steps lead, in world space, when about is empty |
| `about` | `entity` |  | The entity it thinks about: go steps lead to it and distance is measured to it |

| Method | What it does |
| --- | --- |
| `int32_t act ( const char* name )` | The place of an act among the four, or -1 when it is not being done |
| `bool doing ( const char* name )` | Whether an act is being done and has no answer yet |
| `bool began ( const char* name )` | Whether an act began on this tick |
| `float seconds ( const char* name )` | How many seconds an act has gone on |
| `void done ( const char* name )` | Says that an act went well; the mind thinks again on the next tick |
| `void failed ( const char* name )` | Says that an act did not work out; the mind thinks again on the next tick |
| `bool set ( const char* fact, float value )` | Sets a fact; false when all 16 are taken |
| `float get ( const char* fact, float fallback )` | Reads a fact, or `fallback` when it was never set |

### deed_sent

A word sent by a deed or by game code; deeds that hear it start

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `word` | `uint32_t` | `0` | The word, as `event_key` of it |
| `value` | `float` | `0.0f` | A number sent along |
| `from` | `entity` |  | Who sent it; the deed that hears it knows it as other |

### deeds

Runs the deeds of a file: when something happens, it does something, without code

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The deeds file in the game's folder, such as door.deeds |
| `running` | `bool` | `true` | On runs its deeds; off stops them where they are |

| Method | What it does |
| --- | --- |
| `int32_t find ( const char* value )` | The place of a value among the sixteen, or -1 |
| `bool has ( const char* value )` | Whether it holds a value with that name |
| `float get ( const char* value, float fallback )` | Reads a value, or `fallback` when there is none with that name |
| `bool set ( const char* value, float to )` | Changes a value, or adds it; false when all 16 are taken |

### way_kind

What is asked about the ground

| Value | What it does |
| --- | --- |
| `PATH` | The way from `from` to `to` |
| `NEAREST` | The nearest ground to `from` |
| `STRAIGHT` | Whether one can walk straight from `from` to `to` |

### way_ask

A question for `ways.many`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `way_kind` | `way_kind :: PATH` | What is asked |
| `from` | `vector3` |  | Where it starts |
| `to` | `vector3` |  | Where it goes |
| `radius` | `float` | `0.4f` | How wide the walker is, without `who` |
| `height` | `float` | `2.0f` | How tall the walker is, without `who` |
| `who` | `entity` |  | An entity with a `nav_agent_3d` whose size, mesh and costs count |
| `mesh` | `entity` |  | The mesh to ask; none finds one that fits |

### way_found

The answer to a `way_ask`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `found` | `bool` | `false` | Whether there is one |
| `length` | `float` | `0.0f` | How long it is, in meters |
| `corners` | `int32_t` | `0` | How many corners the way has |
| `at` | `vector3` |  | Where it ends |

## network.h

### net_entity

Makes the server send this entity to the players

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `id` | `uint32_t` | `0` | The entity's network id, given by the server |
| `owner` | `int32_t` | `- 1` | The slot of the client that controls it; -1 is the server |
| `priority` | `float` | `1.0f` | How much more often than others it is sent when a snapshot is full |
| `distance` | `float` | `0.0f` | How far from a client's own entity it is still sent; 0 uses the server's setting |

### net_input

What one player of a network game does this tick, on that player's entity. Its fields are those of `input`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `move` | `vector2` |  | The move direction |
| `look` | `vector2` |  | How far the view turned this tick |
| `axes` | `float [ LATHE_INPUT_AXES ]` | `{ }` | The project's other axes |
| `buttons` | `uint32_t` | `0` | The actions held when the tick ends, one bit each |
| `pressed` | `uint32_t` | `0` | The actions pressed during the tick |
| `aim` | `vector2` |  | Where the player looks, in radians |
| `start_move` | `vector2` |  | The move direction when the tick began |
| `start_aim` | `vector2` |  | The aim when the tick began |
| `start_buttons` | `uint32_t` | `0` | The actions held when the tick began |
| `lost` | `uint32_t` | `0` | How many changes did not fit in `events` |
| `event_count` | `uint32_t` | `0` | How many changes the tick had |
| `events` | `input_event [ LATHE_INPUT_EVENTS ]` |  | The changes, in the order they happened |

### network_role

What this computer is in a network game

| Value | What it does |
| --- | --- |
| `NETWORK_OFFLINE` | Not in one |
| `NETWORK_SERVER` | The server, which decides |
| `NETWORK_CLIENT` | A player's computer |

### network_end

Why the last network game ended

| Value | What it does |
| --- | --- |
| `NETWORK_END_NONE` | It did not, or there was none |
| `NETWORK_END_LEFT` | This player left |
| `NETWORK_END_CLOSED` | The server closed it |
| `NETWORK_END_LOST` | The server did not answer, or stopped answering |
| `NETWORK_END_FULL` | There was no place left |
| `NETWORK_END_VERSION` | The server runs another version of the game |
| `NETWORK_END_STRANGER` | It was not the server it was expected to be |
| `NETWORK_END_FAILED` | It could not start: a bad address or port, or one in use |
| `NETWORK_END_PASSWORD` | The password was wrong |
| `NETWORK_END_REMOVED` | The server removed this player |
| `NETWORK_END_LEVEL` | This game lacks files of the level; `online.fetch` gets them |
| `NETWORK_END_CODE` | There is no game with this code |

### lobby_state

How far sharing or finding a game has come

| Value | What it does |
| --- | --- |
| `LOBBY_CLOSED` | Nothing was asked for |
| `LOBBY_LOOKING` | The relay is being asked |
| `LOBBY_LISTED` | The list of games is here |
| `LOBBY_SEEKING` | Waiting for players to be matched with |
| `LOBBY_MATCHED` | Players were found |
| `LOBBY_FAILED` | The relay did not answer or said no |

### network

The network game this computer is in

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `slot` | `int32_t` | `- 1` | This player's number; -1 when it has none |
| `role` | `uint32_t` | `NETWORK_OFFLINE` | What this computer is, one of `network_role` |
| `server_tick` | `int64_t` | `0` | The newest tick heard from the server |
| `rtt` | `float` | `0.0f` | How long a message takes to the server and back, in seconds |
| `delay` | `float` | `0.0f` | How far behind the server the others are shown, in seconds |
| `clients` | `int32_t` | `0` | How many players are connected |
| `corrections` | `uint32_t` | `0` | How often the server put this computer right |
| `guesses` | `uint32_t` | `0` | How many events were guessed ahead of the server |
| `wrong_guesses` | `uint32_t` | `0` | How many of those were wrong |
| `joining` | `bool` | `false` | Whether it is still joining, or coming back after the connection was lost |
| `watching` | `bool` | `false` | Whether this player only watches |
| `ended` | `uint32_t` | `NETWORK_END_NONE` | Why the last game ended, one of `network_end` |
| `level_files` | `int64_t` | `0` | How many files of the level are missing |
| `level_bytes` | `int64_t` | `0` | How large they are together |
| `level_got` | `int64_t` | `0` | How many of those bytes have come |
| `lobby` | `uint32_t` | `LOBBY_CLOSED` | How far sharing or finding a game has come, one of `lobby_state` |
| `waiting` | `int32_t` | `0` | How many players wait for the same kind of match |

### net_peer

The event of a player who joined or left

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `slot` | `int32_t` | `- 1` | The player |
| `joined` | `bool` | `false` | Whether the player joined, or left |

### net_away

The event of a player whose connection was lost, or who is back

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `slot` | `int32_t` | `- 1` | The player |
| `away` | `bool` | `false` | Whether the player is away, or back |

### odd_kind

What was too even to be a hand, in a `net_odd`

| Value | What it does |
| --- | --- |
| `ODD_PRESSES` | The time from one press of a button to the next |
| `ODD_HOLDS` | The time a button was held |
| `ODD_SWAPS` | The time from letting go of one direction to moving the opposite way |

### net_odd

The event of a player whose presses are as even as a machine's. A reason to look at a recording, not proof

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `slot` | `int32_t` | `- 1` | The player |
| `kind` | `uint32_t` | `ODD_PRESSES` | What was so even, one of `odd_kind` |
| `action` | `uint32_t` | `0` | The button's bit, or for swaps 0 for left and right and 1 for forward and back |
| `milliseconds` | `float` | `0.0f` | The average length |
| `spread` | `float` | `0.0f` | How much the lengths differed, in milliseconds |

### guess_answer

The event that says whether a guessed event was right

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `guess` | `int32_t` | `0` | The guess's number |
| `right` | `bool` | `false` | Whether the server sent the event too |

### net_sight

What a player can see. The server does not send what is hidden from it, so a changed game cannot show it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `team` | `int32_t` | `- 1` | Players of the same team are always sent to each other; -1 is on no team |
| `speed` | `float` | `8.0f` | The fastest it runs, in meters a second (0.0 to 1000.0) |
| `climb` | `float` | `5.0f` | The fastest it rises, in meters a second (0.0 to 1000.0) |

### net_wall

A box that blocks sight for `net_sight`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector3` |  | The box that blocks sight; 0 uses its collider_3d |
| `center` | `vector3` |  | The middle of that box, in the entity's own space |

### net_ahead

Lets a player's computer move the bodies the player pushes at once, and the server put them right

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `reach` | `float` | `8.0f` | While a player is within this many meters, that player's own computer moves it at once and is put right by the server (0.0 to 1000.0) |
| `velocity` | `vector3` |  | Set each tick from the body, for the players who move it at once |
| `angular_velocity` | `vector3` |  | Set each tick from the body, for the players who move it at once |
| `asleep` | `bool` | `false` | Set each tick from the body, for the players who move it at once |

### net_soft

Gives a cloth or a liquid the same shape for every player: the server sends it again and again

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `every` | `float` | `0.2f` | The shortest time between two shapes the server sends, in seconds (0.0 to 10.0) |
| `most` | `float` | `32.0f` | The most it may cost each player, in kilobytes a second; the server then sends less often, 0 sets no limit (0.0 to 100000.0) |
| `close` | `float` | `0.1f` | The time in which a player's computer closes half the difference, in seconds; 0 closes it at once (0.0 to 10.0) |

### net_lent

Lets a player's computer move this entity itself

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `slot` | `int32_t` | `- 1` | The player whose computer moves it; -1 is the server |
| `speed` | `float` | `20.0f` | The fastest that player may move it, in units a second; faster ends the loan, 0 allows any speed (0.0 to 100000.0) |

### match_wish

The match a player looks for, for `online.seek`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `const char*` | `""` | What the game calls this sort of match, such as `ranked 5v5` |
| `players` | `int32_t` | `2` | How many players it takes, from 2 to 255 |
| `skill` | `int32_t` | `0` | The player's rating, in units the game picks |
| `reach` | `int32_t` | `100` | How far from it the others may be. It grows while the player waits |
| `group` | `const char*` | `nullptr` | A word friends share to be matched together |
| `group_players` | `int32_t` | `1` | How many friends there are |
| `may_host` | `bool` | `true` | Whether this computer may host |
| `level` | `const char*` | `nullptr` | The level to host with |

### listing

One game in the relay's list, from `online.listings`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `code` | `const char*` | `""` | The code to join it with |
| `name` | `const char*` | `""` | Its name |
| `details` | `const char*` | `""` | What its host says about it |
| `level` | `const char*` | `""` | The level it plays |
| `players` | `int32_t` | `0` | How many play |
| `most` | `int32_t` | `0` | How many it takes |
| `locked` | `bool` | `false` | Whether it asks for a password |

## online.h

### online

A parameter of any system: hosts, joins, finds and leaves network games

| Method | What it does |
| --- | --- |
| `void host ( int32_t port, bool only_here, const char* password, const char* level )` | Starts a server in this program and joins it as its first player |
| `void join ( const char* address, const char* password )` | Joins a server at an address, or a shared game by its code |
| `void watch ( const char* address, const char* password )` | Joins only to watch |
| `void share ( )` | Asks the relay for a code that others join the hosted game with |
| `const char* code ( )` | That code, or an empty text until there is one |
| `void list ( const char* name, const char* details )` | Shares the hosted game and puts it in the relay's list |
| `void browse ( bool shown )` | Asks for the relay's list, or stops |
| `void seek ( const match_wish& wish )` | Asks the relay for a match with players alike |
| `void seek_end ( )` | Stops asking |
| `int32_t listings ( const listing* out )` | Points at the games in the list and gives how many there are |
| `void fetch ( )` | Gets the files of the level this game lacks, and then joins |
| `void leave ( )` | Leaves the game |
| `void steady ( int32_t milliseconds )` | Shows the others this much later, in milliseconds, so an uneven connection looks smooth |
| `void meter ( bool shown )` | Shows or hides the network numbers on the screen |
| `void talk ( bool on )` | Turns this player's voice on or off |
| `void mute ( int32_t slot, bool on )` | Stops hearing a player, or hears them again |
| `bool speaking ( int32_t slot )` | Whether a player is talking now |

## panes.h

### pane

What a window or an inspector of your own is drawn with: words, buttons and values, one under the other, asked for again in every frame

| Method | What it does |
| --- | --- |
| `void words ( const char* said, const kinds&  )` | Writes a line, with a value for each `{}` |
| `void heading ( const char* said, const kinds&  )` | Writes the title of a part |
| `void quiet ( const char* said, const kinds&  )` | Writes a line that stands back |
| `void warning ( const char* said, const kinds&  )` | Writes a line in the color of warnings |
| `void fault ( const char* said, const kinds&  )` | Writes a line in the color of mistakes |
| `bool button ( const char* title )` | Draws a button; yes in the frame it is pressed |
| `bool check ( const char* title, bool& value )` | Draws a box to tick and changes the value with it; yes in the frame it changes |
| `bool number ( const char* title, double& value, double least, double most )` | Draws a number to type or drag and changes the value with it; yes in the frame it changes |
| `bool slider ( const char* title, double& value, double least, double most )` | Draws a slider between two numbers and changes the value with it; yes in the frame it changes |
| `const char* text ( const char* title, const char* fallback )` | Draws a field to type in and gives what is in it. The editor keeps the words |
| `int32_t choice ( const char* title, const char* , int32_t now )` | Draws a list to pick from and gives the place of the picked one |
| `void begin_row ( )` | Puts what follows side by side, until `end_row` |
| `void end_row ( )` | Ends a row |
| `double& keep ( const char* key, double fallback )` | A number the editor keeps for this window under a name, for what people set in it |
| `double& share ( const char* key, double fallback )` | Like `keep`, but the same number for every window, inspector and scene tool of the game |
| `void run ( const char* command, const kinds&  )` | Runs a command of the editor once the frame is drawn, with a value for each `{}`. Each is an undo step |
| `const char* answer ( )` | What the last command this window ran gave back |
| `int32_t selected_count ( )` | How many entities are selected |
| `uint64_t selected ( int32_t index )` | The id of a selected entity, by its place in the selection; 0 when there is none |
| `int32_t find ( const char* component )` | Finds the entities that have a component, by its name, and says how many there are |
| `uint64_t found ( int32_t index )` | The id of an entity of the last `find`, by its place |
| `const char* name ( uint64_t id )` | The name of an entity as the hierarchy shows it |
| `const char* read ( uint64_t id, const char* field )` | What a field of an entity holds, as `component.field`, written as in a scene file; empty when it has none |
| `uint64_t owner ( )` | For an inspector: the id of the entity it shows; 0 in a window |
| `void fields ( )` | For an inspector: draws all the rows the component would have without it |
| `void field ( const char* name )` | For an inspector: draws the usual row of one field |
| `void set ( const char* field, const kind& value )` | For an inspector: changes a field of the component, as one undo step |
| `bool playing ( )` | Whether the game runs, so that entities and values are those of the running game |

## physics.h

### body_kind

How a body moves

| Value | What it does |
| --- | --- |
| `BODY_DYNAMIC` | By forces and by what hits it |
| `BODY_KINEMATIC` | Only as the game moves it, pushing others aside |
| `BODY_STATIC` | Not at all |

### collider_shape

The shape of a `collider_3d`

| Value | What it does |
| --- | --- |
| `COLLIDER_BOX` | A box |
| `COLLIDER_SPHERE` | A sphere |
| `COLLIDER_CAPSULE` | A cylinder with round ends |
| `COLLIDER_CYLINDER` | A cylinder |
| `COLLIDER_CONE` | A cone |
| `COLLIDER_MODEL` | The model's own triangles |
| `COLLIDER_WRAP` | One tight wrap around the model, without hollows |
| `COLLIDER_PIECES` | Several wraps that follow the model's hollows |
| `COLLIDER_HEIGHTS` | The ground of a `heights_3d` |

### collider_2d_shape

The shape of a `collider_2d`

| Value | What it does |
| --- | --- |
| `COLLIDER_2D_BOX` | A box |
| `COLLIDER_2D_CIRCLE` | A circle |
| `COLLIDER_2D_CAPSULE` | A box with round ends |
| `COLLIDER_2D_OUTLINE` | The points of an `outline_2d` |

### collision_kind

What a collision event tells

| Value | What it does |
| --- | --- |
| `COLLISION_BEGIN` | The two began to touch |
| `COLLISION_END` | They stopped touching |

### rigid_body_3d

Lets physics move an entity in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `BODY_DYNAMIC` | Dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves |
| `mass` | `float` | `1.0f` | Kilograms |
| `linear_damping` | `float` | `0.0f` | How fast moving dies away, per second |
| `angular_damping` | `float` | `0.05f` | How fast turning dies away, per second |
| `gravity_scale` | `float` | `1.0f` | 0 floats, 2 falls twice as hard |
| `velocity` | `vector3` |  | Meters a second |
| `angular_velocity` | `vector3` |  | Radians a second about each axis |
| `sleep_time` | `float` | `0.0f` | How long the body has been still, in seconds |
| `can_sleep` | `bool` | `true` | Off keeps the body awake |
| `asleep` | `bool` | `false` | Whether it lies still and costs nothing until something touches it |
| `lock_rotation` | `bool` | `false` | Keeps the body from turning, as for a character |

### collider_3d

The shape of an entity for physics in 3D. Without a body it stands still, as a wall does

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `COLLIDER_BOX` | Its shape, one of `collider_shape` |
| `size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | A box's full size, in meters |
| `radius` | `float` | `0.5f` | A sphere's, capsule's, cylinder's or cone's radius, in meters |
| `height` | `float` | `1.0f` | The full height of a capsule, cylinder or cone, in meters |
| `center` | `vector3` |  | Where the shape sits from the entity's origin |
| `friction` | `float` | `0.6f` | Two colliders rub with the square root of the product of their frictions |
| `bounce` | `float` | `0.0f` | Two colliders bounce with the larger bounce |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `sensor` | `bool` | `false` | Reports what enters and leaves it and pushes nothing |
| `part` | `bool` | `false` | Belongs to the body above it in the hierarchy |
| `pieces` | `int32_t` | `16` | The most pieces the model is split into (1.0 to 64.0) |
| `slack` | `float` | `0.02f` | How deep a hollow may be filled, as a share of the model's longest side (0.0 to 1.0) |
| `surface` | `text` |  | What it is made of, such as steel; queries give it |
| `model` | `text` |  | The file a model, wrap or pieces shape is made from; empty takes the entity's own |

### heights_3d

Ground made from heights, for hills

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `picture` | `text` |  | A picture, or a height file such as .r16, .hgt or .asc. Black is the lowest ground, white the highest; the top of the picture is toward -z, and where it is clear there is a hole |
| `size` | `vector3` | `{ 100.0f , 10.0f , 100.0f }` | How wide it is, how high white stands above black, and how deep it is, in meters |
| `shown` | `bool` | `false` | Draws the ground, in the entity's material; off when a model shows it |
| `shadows` | `bool` | `true` | The drawn ground throws shadows |

### rigid_body_2d

Lets physics move an entity in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `BODY_DYNAMIC` | Dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves |
| `mass` | `float` | `1.0f` | Kilograms |
| `linear_damping` | `float` | `0.0f` | How fast moving dies away, per second |
| `angular_damping` | `float` | `0.05f` | How fast turning dies away, per second |
| `gravity_scale` | `float` | `1.0f` | 0 floats, 2 falls twice as hard |
| `velocity` | `vector2` |  | Units a second |
| `angular_velocity` | `float` | `0.0f` | Radians a second |
| `sleep_time` | `float` | `0.0f` | How long the body has been still, in seconds |
| `can_sleep` | `bool` | `true` | Off keeps the body awake |
| `asleep` | `bool` | `false` | Whether it lies still and costs nothing until something touches it |
| `lock_rotation` | `bool` | `false` | Keeps the body from turning, as for a character |

### collider_2d

The shape of an entity for physics in 2D. Without a body it stands still, as a wall does

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `COLLIDER_2D_BOX` | Its shape, one of `collider_2d_shape` |
| `size` | `vector2` | `{ 1.0f , 1.0f }` | A box's full size, in units |
| `radius` | `float` | `0.5f` | A circle's or capsule's radius, in units |
| `height` | `float` | `1.0f` | The full height of a capsule, in units |
| `center` | `vector2` |  | Where the shape sits from the entity's origin |
| `friction` | `float` | `0.6f` | Two colliders rub with the square root of the product of their frictions |
| `bounce` | `float` | `0.0f` | Two colliders bounce with the larger bounce |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `sensor` | `bool` | `false` | Reports what enters and leaves it and pushes nothing |
| `part` | `bool` | `false` | Belongs to the body above it in the hierarchy |
| `surface` | `text` |  | What it is made of, such as steel; queries give it |

### outline_2d

The points of a 2D shape, for its picture and its collider

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `points` | `vector2 [ LATHE_OUTLINE_POINTS ]` | `{ { - 0.5f , - 0.5f } , { 0.5f , - 0.5f } , { 0.5f , 0.5f } , { - 0.5f , 0.5f } }` | The corners, in the entity's frame |
| `count` | `uint32_t` | `4` | How many of the points are used (2.0 to 32.0) |
| `closed` | `bool` | `true` | Joins the last point to the first and fills the inside; off for a line of ground, which holds what is on its left as it is drawn |
| `round` | `bool` | `false` | Bends the sides into a smooth curve through the points |

### ribbon_2d

Draws ground or a path along an `outline_2d`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `edge` | `text` |  | The picture laid along the entity's outline_2d, its top on the outside |
| `fill` | `text` |  | The picture repeated inside a closed outline |
| `color` | `vector4` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | The color it is tinted with |
| `width` | `float` | `0.5f` | How thick the edge is, in units |
| `length` | `float` | `1.0f` | How far along the outline the edge's picture reaches before it starts over, in units |
| `outside` | `float` | `0.5f` | How much of the edge lies outside the outline: 0 none, 1 all (0.0 to 1.0) |
| `tile` | `float` | `1.0f` | The size of one repeat of the fill, in units |
| `fits` | `bool` | `false` | Whether an open edge's repeats are stretched a little to end with a whole one; a closed one's always are |
| `smooth` | `bool` | `false` | Whether its pictures are blended when enlarged |

### collision_3d

The event of two things in 3D that begin or stop touching

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `a` | `entity` |  | One of the two |
| `b` | `entity` |  | The other |
| `point` | `vector3` |  | Where they touch |
| `normal` | `vector3` |  | The way the surface faces there |
| `speed` | `float` | `0.0f` | How fast they came together, in meters a second |
| `sliding` | `float` | `0.0f` | How fast they slide along each other |
| `kind` | `uint32_t` | `COLLISION_BEGIN` | Whether they began or stopped, one of `collision_kind` |
| `sensor` | `bool` | `false` | Whether one of them is a sensor |

### collision_2d

The event of two things in 2D that begin or stop touching

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `a` | `entity` |  | One of the two |
| `b` | `entity` |  | The other |
| `point` | `vector2` |  | Where they touch |
| `normal` | `vector2` |  | The way the surface faces there |
| `speed` | `float` | `0.0f` | How fast they came together |
| `sliding` | `float` | `0.0f` | How fast they slide along each other |
| `kind` | `uint32_t` | `COLLISION_BEGIN` | Whether they began or stopped, one of `collision_kind` |
| `sensor` | `bool` | `false` | Whether one of them is a sensor |

### flow

How the game's time runs, for pausing and slow motion

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `speed` | `float` | `1.0f` | How fast the game runs against the clock, on top of the project's own speed. A tick keeps its length, there are only more or fewer of them a second |
| `paused` | `uint32_t` | `0` | While it is not 0, only the tick systems marked always run |

### random_settings

The number that the game's random numbers begin from

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `seed` | `uint64_t` | `1` | Every system's random numbers follow from it; the same seed gives the same game |

### joint_kind

What a `joint_3d` leaves free

| Value | What it does |
| --- | --- |
| `JOINT_FIXED` | Nothing |
| `JOINT_HINGE` | Turning about the axis, as a door does |
| `JOINT_SLIDER` | Moving along the axis |
| `JOINT_BALL` | Turning every way |
| `JOINT_DISTANCE` | Everything but the length between the two |
| `JOINT_SPRING` | Everything, drawn toward its length |
| `JOINT_CONE` | Tipping and twisting within limits, for shoulders and hips |
| `JOINT_PULL` | Everything, drawn toward a place, for dragging things |
| `JOINT_GEAR` | Turns one joint with another by their teeth |
| `JOINT_WHEEL` | Spinning about the axis, on a spring |
| `JOINT_PER_AXIS` | What `joint_axes_3d` says, axis by axis |

### joint_2d_kind

What a `joint_2d` leaves free

| Value | What it does |
| --- | --- |
| `JOINT_2D_FIXED` | Nothing |
| `JOINT_2D_PIN` | Turning about a point |
| `JOINT_2D_SLIDER` | Moving along the axis |
| `JOINT_2D_DISTANCE` | Everything but the length between the two |
| `JOINT_2D_SPRING` | Everything, drawn toward its length |
| `JOINT_2D_GEAR` | Turns one joint with another by their teeth |
| `JOINT_2D_WHEEL` | Spinning, on a spring |
| `JOINT_2D_PULL` | Everything, drawn toward a place, for dragging things |
| `JOINT_2D_RUB` | Everything, slowed as if it rubbed on the other body or the world |
| `JOINT_2D_FOLLOW` | Everything, drawn to a place and turned to an angle |

### axis_hold

What a `joint_axes_3d` does with one axis

| Value | What it does |
| --- | --- |
| `AXIS_LOOSE` | Leaves it free |
| `AXIS_RANGED` | Keeps it within limits |
| `AXIS_HELD` | Holds it still |

### joint_3d

Joins two bodies in 3D, as a hinge or a spring does

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `body` | `entity` |  | The body it holds; none for the entity it is on |
| `to` | `entity` |  | The body it is joined to; none for the world |
| `kind` | `uint32_t` | `JOINT_BALL` | What it leaves free |
| `anchor` | `vector3` |  | Where the two meet, in the frame of the entity the joint is on |
| `axis` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | The joint's axis, in the frame of its entity |
| `side` | `vector3` | `{ 1.0f , 0.0f , 0.0f }` | The direction its angles are measured from |
| `far_end` | `vector3` |  | The other end of a distance, spring or pull, in the frame of the other body or in the world |
| `collide` | `bool` | `false` | The two bodies still collide with each other |
| `limited` | `bool` | `false` | Keeps the free motion between lower and upper |
| `motor` | `bool` | `false` | Drives the free motion |
| `broken` | `bool` | `false` | Set when it breaks; turn it off to join the bodies again where they are |
| `exact` | `bool` | `false` | Solves it together with the exact joints it is linked to, so long chains and heavy loads neither stretch nor sag |
| `lower` | `float` | `0.0f` | The least it may go: degrees for turning, meters for moving |
| `upper` | `float` | `0.0f` | The most it may go: degrees for turning, meters for moving |
| `swing` | `vector2` |  | How far a cone tips about side and across it, in degrees |
| `motor_speed` | `float` | `0.0f` | Degrees or meters a second |
| `motor_strength` | `float` | `100.0f` | The most the motor pushes, in newton meters or newtons |
| `length` | `float` | `- 1.0f` | The length a distance or spring holds; -1 for the length it is made with |
| `hertz` | `float` | `2.0f` | How stiff a spring, pull or wheel is |
| `damping` | `float` | `0.5f` | How fast a spring settles; 1 without swinging past |
| `teeth` | `vector2` | `{ 1.0f , 1.0f }` | The teeth of a gear's two wheels |
| `strength` | `float` | `0.0f` | The force that breaks it, in newtons; 0 never breaks |
| `turn_strength` | `float` | `0.0f` | The torque that breaks it, in newton meters; 0 never breaks |
| `force` | `float` | `0.0f` | The force it carries, in newtons |
| `torque` | `float` | `0.0f` | The torque it carries, in newton meters |
| `moved` | `float` | `0.0f` | How far it has turned in degrees, or slid or stretched |

### rope_3d

A rope, chain or cable in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `to` | `entity` |  | What its far end is tied to; none leaves that end free |
| `along` | `entity` |  | An entity with a path_3d it is laid along when it first appears, from its start over every point; none lets it hang |
| `start` | `vector3` |  | Where it is tied, in the frame of its own entity |
| `end` | `vector3` |  | Where its far end is tied, in the frame of the other entity |
| `color` | `vector4` | `{ 0.62f , 0.5f , 0.36f , 1.0f }` | Its color |
| `length` | `float` | `- 1.0f` | Its full length, in meters; -1 for the distance it starts with. Change it to reel the rope in or out |
| `pieces` | `uint32_t` | `16` | How many straight pieces it bends between; changing it lays the rope again (1.0 to 256.0) |
| `radius` | `float` | `0.03f` | Half its thickness, in meters |
| `mass` | `float` | `1.0f` | What the whole rope weighs, in kilograms |
| `friction` | `float` | `0.6f` | Two colliders rub with the square root of the product of their frictions |
| `bend` | `float` | `0.0f` | How hard it is to bend, in newton square meters; 0 for a limp rope, 10 for a steel cable a centimeter thick |
| `damping` | `float` | `0.5f` | The share of its speed it loses each second |
| `strength` | `float` | `0.0f` | The pull that snaps it where it is tightest, in newtons; 0 never snaps |
| `cut_at` | `float` | `- 1.0f` | Cuts it this far along, from 0 at the start to 1 at the end; -1 leaves it whole (-1.0 to 1.0) |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `force` | `float` | `0.0f` | The pull it carries where it is tightest, in newtons |
| `collide` | `bool` | `true` | Rests on and wraps around other bodies, except the two it is tied to |

### rope_2d

A rope or chain in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `to` | `entity` |  | What its far end is tied to; none leaves that end free |
| `start` | `vector2` |  | Where it is tied, in the frame of its own entity |
| `end` | `vector2` |  | Where its far end is tied, in the frame of the other entity |
| `color` | `vector4` | `{ 0.62f , 0.5f , 0.36f , 1.0f }` | Its color |
| `length` | `float` | `- 1.0f` | Its full length, in units; -1 for the distance it starts with. Change it to reel the rope in or out |
| `pieces` | `uint32_t` | `16` | How many straight pieces it bends between; changing it lays the rope again (1.0 to 256.0) |
| `radius` | `float` | `0.03f` | Half its thickness, in units |
| `mass` | `float` | `1.0f` | What the whole rope weighs, in kilograms |
| `friction` | `float` | `0.6f` | Two colliders rub with the square root of the product of their frictions |
| `bend` | `float` | `0.0f` | How hard it is to bend, in newton square meters; 0 for a limp rope, 10 for a steel cable a centimeter thick |
| `damping` | `float` | `0.5f` | The share of its speed it loses each second |
| `strength` | `float` | `0.0f` | The pull that snaps it where it is tightest, in newtons; 0 never snaps |
| `cut_at` | `float` | `- 1.0f` | Cuts it this far along, from 0 at the start to 1 at the end; -1 leaves it whole (-1.0 to 1.0) |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `force` | `float` | `0.0f` | The pull it carries where it is tightest, in newtons |
| `collide` | `bool` | `true` | Rests on and wraps around other bodies, except the two it is tied to |

### conveyor_3d

Moves what lies on a collider along, as a belt does

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `speed` | `vector3` | `{ 1.0f , 0.0f , 0.0f }` | How fast the collider's surface runs, in meters a second, turned with the entity |
| `turn` | `float` | `0.0f` | How fast the surface turns about the entity's own up, in degrees a second |

### conveyor_2d

Moves what lies on a 2D collider along

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `speed` | `vector2` | `{ 1.0f , 0.0f }` | How fast the collider's surface runs, in units a second, turned with the entity |
| `turn` | `float` | `0.0f` | How fast the surface turns about the entity's middle, in degrees a second |

### one_way_3d

Lets things through a collider from one side

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `open` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | The side that holds, turned with the entity; bodies pass from every other side |
| `spread` | `float` | `60.0f` | How far from open a surface may lean and still hold, in degrees (0.0 to 89.0) |

### one_way_2d

Lets things through a 2D collider from one side, for platforms

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `open` | `vector2` | `{ 0.0f , 1.0f }` | The side that holds, turned with the entity; bodies pass from every other side |
| `spread` | `float` | `60.0f` | How far from open a surface may lean and still hold, in degrees (0.0 to 89.0) |

### vehicle_kind

What a `vehicle` drives on

| Value | What it does |
| --- | --- |
| `VEHICLE_WHEELS` | Wheels |
| `VEHICLE_TRACKS` | Tracks: the sides run apart to steer |
| `VEHICLE_HOVER` | Cushions of air |

### vehicle_split

How the driven wheels share the engine's torque

| Value | What it does |
| --- | --- |
| `SPLIT_OPEN` | Each gets the same |
| `SPLIT_LIMITED` | Their speeds are held together, up to `split_torque` |
| `SPLIT_LOCKED` | They always turn alike |

### vehicle

Drives a body as a car, a tank or a hovercraft. Its wheels are entities under it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `VEHICLE_WHEELS` | What carries it: wheels, tracks that turn by running apart, or air under its wheels |
| `throttle` | `float` | `0.0f` | How far the pedal is down; below 0 backs up (-1.0 to 1.0) |
| `steer` | `float` | `0.0f` | 1 steers fully right, -1 fully left (-1.0 to 1.0) |
| `brake` | `float` | `0.0f` | How hard every wheel is braked (0.0 to 1.0) |
| `hold` | `float` | `0.0f` | How far the hand brake is pulled (0.0 to 1.0) |
| `steer_rate` | `float` | `3.0f` | How fast it steers, in full turns of the wheels from straight a second |
| `steer_ease` | `float` | `30.0f` | The speed at which it steers half as far, in meters a second; 0 steers fully at any speed |
| `torque` | `float` | `300.0f` | The engine's greatest torque, in newton meters |
| `idle` | `float` | `900.0f` | Turns a minute with the pedal up |
| `peak` | `float` | `4000.0f` | Turns a minute at the greatest torque |
| `limit` | `float` | `6500.0f` | The most turns a minute |
| `engine_inertia` | `float` | `0.2f` | How slowly the engine changes speed, in kilogram square meters |
| `engine_drag` | `float` | `0.2f` | How hard it slows the car with the pedal up, as a share of its torque |
| `gears` | `uint32_t` | `5` | How many gears drive it forward (1.0 to 12.0) |
| `low_gear` | `float` | `3.6f` | Turns of the engine for one of the axle in first |
| `high_gear` | `float` | `0.8f` | The same in the highest gear; the others are spread evenly by speed |
| `reverse_gear` | `float` | `3.4f` | The same in reverse |
| `final_gear` | `float` | `3.7f` | Turns of the axle for one of the wheels |
| `shift_up` | `float` | `5700.0f` | Turns a minute above which it takes the next gear |
| `shift_down` | `float` | `2200.0f` | Turns a minute below which it takes the one before |
| `shift_time` | `float` | `0.25f` | Seconds without drive while it shifts |
| `split` | `uint32_t` | `SPLIT_OPEN` | How driven wheels share the torque: open gives each the same, limited holds their speeds together up to split torque, locked always |
| `split_torque` | `float` | `400.0f` | The torque a limited split can hold, in newton meters |
| `assist` | `float` | `1.0f` | How far it eases the engine and the brakes to keep the wheels from slipping (0.0 to 1.0) |
| `drag` | `float` | `0.45f` | The force of the air at 1 meter a second, in newtons; it grows with the square of speed |
| `press` | `float` | `0.0f` | How hard the air presses it down at 1 meter a second, in newtons |
| `lean` | `float` | `0.6f` | How far cornering tips it: 1 as its mass and height say, 0 not at all (0.0 to 1.0) |
| `sway` | `float` | `0.3f` | How stiffly the bar between two wheels of an axle holds it level, as a share of their springs |
| `balance` | `float` | `0.0f` | Holds it upright and leans it into curves as a rider does, for two wheels (0.0 to 1.0) |
| `turn_torque` | `float` | `20000.0f` | What turns tracks and hovers, in newton meters |
| `turn_speed` | `float` | `70.0f` | How fast tracks and hovers turn, in degrees a second |
| `thrust` | `float` | `12000.0f` | What drives a hover, in newtons |
| `glide` | `float` | `2.0f` | How fast a hover loses speed sideways, per second |
| `automatic` | `bool` | `true` | Picks its own gears and brakes with the pedal before it backs up |
| `gear` | `int32_t` | `0` | 0 is neutral, -1 reverse; it picks its own while automatic is on |
| `engine_speed` | `float` | `0.0f` | Turns a minute; written every tick |
| `steered` | `float` | `0.0f` | How far it steers now, from -1 to 1 |
| `speed` | `float` | `0.0f` | Meters a second forward; written every tick |

### vehicle_wheel

One wheel of a `vehicle`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `radius` | `float` | `0.35f` | In meters |
| `width` | `float` | `0.22f` | In meters |
| `mass` | `float` | `18.0f` | In kilograms; heavy wheels take longer to spin up |
| `up` | `float` | `0.1f` | How far the spring lets it rise above where it was placed, in meters |
| `down` | `float` | `0.15f` | How far it drops below where it was placed, in meters |
| `hertz` | `float` | `1.7f` | How often a second the body swings on its spring; higher is stiffer |
| `damping` | `float` | `0.5f` | 0 swings on and on, 1 settles without swinging |
| `turn` | `float` | `0.0f` | How far it turns at full steering, in degrees; below 0 turns the other way |
| `brake` | `float` | `1500.0f` | The brake's torque, in newton meters |
| `hold` | `float` | `0.0f` | The hand brake's torque, in newton meters |
| `grip` | `float` | `1.1f` | The most it pushes along, as a share of the weight on it |
| `side_grip` | `float` | `1.0f` | The most it holds sideways, as a share of the weight on it |
| `peak_slip` | `float` | `0.1f` | How much faster than the ground it turns when it pushes hardest, as a share of its speed |
| `side_peak_slip` | `float` | `0.14f` | How far it drifts to the side when it holds hardest, as a share of its speed |
| `slide` | `float` | `0.8f` | What is left of the grip once it slides |
| `rolling` | `float` | `0.015f` | How hard the ground slows its rolling, as a share of the weight on it; sand is 0.3 |
| `driven` | `bool` | `false` | The engine drives it |
| `touching` | `bool` | `false` | Whether it touches the ground |
| `carries` | `float` | `0.0f` | The mass its spring is set to hold; worked out when a wheel is new |
| `spin` | `float` | `0.0f` | Radians a second; written every tick |
| `load` | `float` | `0.0f` | Newtons on the ground; written every tick |
| `slip` | `float` | `0.0f` | 1 where the grip is greatest, more slides; written every tick |
| `skid` | `float` | `0.0f` | Meters a second it slides over the ground; written every tick |
| `ground` | `entity` |  | What it touches |
| `point` | `vector3d` |  | Where it touches |

### cloth_hold

Which part of a sheet of cloth stays with its entity

| Value | What it does |
| --- | --- |
| `CLOTH_LOOSE` | None |
| `CLOTH_TOP` | The top edge |
| `CLOTH_CORNERS` | The two upper corners |
| `CLOTH_SIDE` | The left edge |
| `CLOTH_ROUND` | All four edges |

### cloth_3d

Cloth: a sheet such as a flag, or a model such as a coat

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `model` | `text` |  | The model it is cut from; empty for a flat sheet |
| `picture` | `text` |  | Its picture |
| `color` | `vector4` | `{ 0.8f , 0.8f , 0.8f , 1.0f }` | Its color |
| `metal` | `float` | `0.0f` | How much it looks like metal, from 0 to 1 (0.0 to 1.0) |
| `rough` | `float` | `0.9f` | How rough it looks, from 0 for a mirror to 1 (0.0 to 1.0) |
| `size` | `vector2` | `{ 2.0f , 2.0f }` | A sheet's width and height, in meters; changing it lays the sheet again |
| `columns` | `int32_t` | `24` | Cells across a sheet; more fold finer and cost more (1.0 to 255.0) |
| `rows` | `int32_t` | `24` | Cells down a sheet; more fold finer and cost more (1.0 to 255.0) |
| `hold` | `uint32_t` | `CLOTH_TOP` | What of a sheet stays with its entity: nothing, its top edge, its two upper corners, its left edge, or all four edges |
| `weight` | `float` | `0.2f` | Kilograms a square meter: 0.05 silk, 0.2 cotton, 0.6 leather |
| `stretch` | `float` | `0.005f` | The share it lengthens when each meter of its width pulls with 100 newtons |
| `shear` | `float` | `0.05f` | The same along its diagonals; more drapes softer |
| `bend` | `float` | `0.05f` | How hard it is to fold, in newton millimeters: 0.005 silk, 0.05 cotton, 1 leather |
| `strength` | `float` | `0.0f` | The pull that tears it, in newtons a meter of width: 100 paper, 1000 thin cotton; 0 never tears |
| `damping` | `float` | `0.2f` | The share of its speed it loses each second besides the air |
| `air` | `float` | `1.2f` | The density of the air it moves in, in kilograms a cubic meter; 0 for none, and then no wind |
| `thickness` | `float` | `0.01f` | How far it stays from what it touches, in meters |
| `friction` | `float` | `0.4f` | Two colliders rub with the square root of the product of their frictions |
| `rate` | `float` | `480.0f` | How many times a second it is solved; more is stiffer and costs more (30.0 to 3840.0) |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `collide` | `bool` | `true` | Rests on and pushes other bodies |
| `folds` | `bool` | `false` | Keeps its own layers apart where it folds; costs about as much again |
| `steps` | `text` |  | What is done to its parts, one step after another, as the Soft Steps view writes them; they run again when the model changes |

### soft_shape

The shape of a `soft_body_3d`

| Value | What it does |
| --- | --- |
| `SOFT_BALL` | A ball |
| `SOFT_BOX` | A box |
| `SOFT_MODEL` | A model |

### soft_body_3d

A soft body, such as jelly or a tire

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `SOFT_BALL` | Its shape, one of `soft_shape` |
| `size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | A ball's or box's full size, in meters; changing it makes the body anew |
| `model` | `text` |  | The closed model a model shape fills |
| `picture` | `text` |  | Its picture |
| `color` | `vector4` | `{ 0.8f , 0.8f , 0.8f , 1.0f }` | Its color |
| `metal` | `float` | `0.0f` | How much it looks like metal, from 0 to 1 (0.0 to 1.0) |
| `rough` | `float` | `0.4f` | How rough it looks, from 0 for a mirror to 1 (0.0 to 1.0) |
| `cells` | `int32_t` | `6` | Cells along its longest side; more bend finer and cost more (1.0 to 32.0) |
| `mass` | `float` | `1.0f` | Kilograms |
| `stiffness` | `float` | `20.0f` | How hard it is to squeeze, in kilopascals: 5 jelly, 50 a foam toy, 1000 rubber |
| `bulge` | `float` | `0.4f` | How much it swells sideways when squeezed: 0 cork, 0.2 foam, 0.4 flesh, 0.49 rubber, which keeps its volume (0.0 to 0.495) |
| `damping` | `float` | `0.2f` | The share of its speed it loses each second |
| `air` | `float` | `0.0f` | The density of the air that slows it and blows on it; 0 for none, 1.2 for outdoor air |
| `friction` | `float` | `0.6f` | Two colliders rub with the square root of the product of their frictions |
| `rate` | `float` | `480.0f` | How many times a second it is solved; more is stiffer and costs more (30.0 to 3840.0) |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `collide` | `bool` | `true` | Rests on and pushes other bodies |
| `steps` | `text` |  | What is done to its parts, one step after another, as the Soft Steps view writes them; they run again when the model changes |

### hair_3d

Strands of hair or grass

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `joint` | `text` |  | The joint of the character above it that carries the hair; empty follows the entity |
| `model` | `text` |  | The surface it grows on; empty grows it on a ball of the size below |
| `picture` | `text` |  | Its color from root to tip, down the picture; each lock takes its own column |
| `material` | `text` |  | A .material file that says how it looks, in place of the picture, color and rough here; one with hair above 0 shines as strands do |
| `color` | `vector4` | `{ 0.2f , 0.11f , 0.06f , 1.0f }` | Its color |
| `rough` | `float` | `0.5f` | How rough it looks, from 0 to 1 (0.0 to 1.0) |
| `size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | The full size of the ball it grows on, in meters |
| `cover` | `float` | `0.55f` | How far down from the top of the surface it grows: 0.5 the upper half, 1 all of it (0.0 to 1.0) |
| `strands` | `int32_t` | `200` | The strands that are simulated (3.0 to 1024.0) |
| `locks` | `int32_t` | `2000` | The locks that are drawn, each between the three strands nearest to it (1.0 to 16384.0) |
| `points` | `int32_t` | `10` | Points along a strand; more bend finer and cost more (4.0 to 32.0) |
| `seed` | `int32_t` | `1` | Another number places the strands another way |
| `length` | `float` | `0.3f` | Meters |
| `uneven` | `float` | `0.2f` | How much shorter the shortest strand is (0.0 to 1.0) |
| `lie` | `float` | `0.8f` | How flat it lies: 0 stands straight out, 1 follows the comb (0.0 to 1.0) |
| `comb` | `vector3` | `{ 0.0f , - 1.0f , - 0.4f }` | The way it is combed, in the entity's own axes |
| `width` | `float` | `0.004f` | How thick a lock is at its root, in meters; wind and drag push more on a wider one |
| `weight` | `float` | `1.0f` | Grams a meter of strand |
| `bend` | `float` | `0.2f` | How hard it is to bend, in newton square millimeters: 0 silk, 0.2 long hair, 5 bristles |
| `hold` | `float` | `0.02f` | How hard it is pulled back to the shape it was combed into, in newtons a meter, most at the root |
| `damping` | `float` | `0.5f` | The share of its speed it loses each second |
| `air` | `float` | `1.2f` | The density of the air that slows it and blows on it; 0 for none, 1.2 for outdoor air |
| `thickness` | `float` | `0.004f` | How far it stays from colliders, in meters |
| `friction` | `float` | `0.3f` | Two colliders rub with the square root of the product of their frictions |
| `rate` | `float` | `480.0f` | How many times a second it is solved; more is stiffer and costs more (30.0 to 3840.0) |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `collide` | `bool` | `true` | Rests on colliders, such as one on the head |

### soft_pin_3d

Fastens a part of a cloth, rope or soft body to an entity

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `held` | `entity` |  | The cloth or soft body it holds; none for the nearest one above it |
| `radius` | `float` | `0.1f` | Holds every point this near when it appears, in meters, and always the nearest one |

### drops_3d

Liquid made of drops, which flows and splashes

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | The box around its entity it fills when it appears, in meters; 0 for none, when only spouts pour it |
| `spacing` | `float` | `0.1f` | How far its drops lie apart, in meters; half as far shows finer and takes eight times as many |
| `most` | `int32_t` | `4000` | The most drops there are at once; a full liquid fills and pours no more (0.0 to 65536.0) |
| `keep` | `float` | `0.0f` | Seconds until a drop dries up; 0 keeps them |
| `color` | `vector4` | `{ 0.15f , 0.4f , 0.55f , 0.7f }` | The last number is how much it hides what is behind it |
| `metal` | `float` | `0.0f` | How much it looks like metal, from 0 to 1 (0.0 to 1.0) |
| `rough` | `float` | `0.05f` | How rough it looks, from 0 for a mirror to 1 (0.0 to 1.0) |
| `density` | `float` | `1000.0f` | Kilograms a cubic meter: 1000 water, 900 oil, 1400 honey; what is lighter floats |
| `thick` | `float` | `1.0f` | How fast drops side by side take on one speed, per second: 1 water, 20 oil, 200 honey |
| `cling` | `float` | `0.0f` | How hard drops pull each other together, in meters a second squared; draws small amounts into beads |
| `friction` | `float` | `0.1f` | Two colliders rub with the square root of the product of their frictions |
| `damping` | `float` | `0.0f` | The share of its speed it loses each second |
| `gravity_scale` | `float` | `1.0f` | How much gravity it feels |
| `rate` | `float` | `240.0f` | How many times a second it is solved; more holds deep liquid firmer and costs more (60.0 to 1920.0) |
| `layer` | `uint32_t` | `0` | The physics layer, 0 to 31 (0.0 to 31.0) |
| `collide` | `bool` | `true` | Rests on and pushes other bodies |

### liquid_spout_3d

Pours drops out

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `liquid` | `entity` |  | The liquid it pours; none for the nearest one above it |
| `flow` | `float` | `10.0f` | Liters a second; below 0 it drains what comes within its radius |
| `speed` | `float` | `2.0f` | How fast it leaves, in meters a second, downward as its entity is turned; faster when the opening is too small for the flow |
| `radius` | `float` | `0.1f` | Of its opening, in meters |

### liquid_meter_3d

Counts the drops inside a box

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `liquid` | `entity` |  | The liquid it measures; none for all |
| `size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | The box it measures in, in meters, turned with its entity |
| `liters` | `float` | `0.0f` | What is in the box; written every tick |

### enclosure_gravity

Which way is down inside an `enclosure`

| Value | What it does |
| --- | --- |
| `ENCLOSURE_AROUND` | The same way as around it |
| `ENCLOSURE_OWN` | Its own way, in its own axes |

### enclosure

A space that moves with everything in it, such as a ship or an elevator

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `gravity_from` | `uint32_t` | `ENCLOSURE_AROUND` | Around keeps the gravity it is in, so things slide when it tilts; own uses the gravity below, turned with it |
| `gravity` | `vector3` | `{ 0.0f , - 9.81f , 0.0f }` | Its own gravity, in its own axes |
| `felt` | `float` | `0.0f` | How much of its own speeding up, braking and turning is felt inside: 0 is calm, 1 is as in the real world (0.0 to 1.0) |
| `size` | `vector3` | `{ 0.0f , 0.0f , 0.0f }` | The box that gathers, in meters or units |
| `center` | `vector3` |  | The middle of that box, from the entity |
| `gathers` | `bool` | `false` | Takes in bodies, walkers and thrown things that come into its box, and lets go of those that leave it |
| `apart` | `bool` | `false` | Hides what is inside from rays and other questions that do not name it |

### enclosure_event

The event of a thing that enters or leaves an `enclosure`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `entity` |  | The thing |
| `enclosure` | `entity` |  | The enclosure |
| `entered` | `bool` | `false` | Whether it entered, or left |

### zone_kind

What a force zone does

| Value | What it does |
| --- | --- |
| `ZONE_PUSH` | Pushes one way, as wind does |
| `ZONE_DRAW` | Draws toward its entity, or drives away |
| `ZONE_WATER` | Holds things up and slows them, as water does |
| `ZONE_CLIMB` | Lets walkers climb |

### zone_fade

How the pull of a drawing zone gets weaker farther out

| Value | What it does |
| --- | --- |
| `ZONE_FADE_NONE` | Not at all |
| `ZONE_FADE_DISTANCE` | With the distance |
| `ZONE_FADE_SQUARE` | With its square |

### force_zone_3d

A part of the world that pushes, draws, floats or is climbed

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `ZONE_PUSH` | What it does to the bodies inside |
| `push` | `vector3` | `{ 0.0f , 10.0f , 0.0f }` | For push, the force, turned with the entity; for climb, the side it is climbed from, and straight up for every side |
| `pull` | `float` | `10.0f` | For draw, the force toward the entity; below 0 drives away |
| `near` | `float` | `1.0f` | For draw, the distance at which the pull is full, in meters; it eases to nothing at the middle |
| `fade` | `uint32_t` | `ZONE_FADE_NONE` | For draw, how the pull falls off farther out than near |
| `density` | `float` | `1000.0f` | For water, kilograms a cubic meter; lighter bodies float |
| `flow` | `vector3` |  | How fast the air or water itself moves, turned with the entity; drag carries bodies along, and it blows on cloth |
| `gust` | `float` | `0.0f` | How much the air swells and turns as it passes cloth: 0 is steady, 1 is stormy |
| `drag` | `float` | `0.0f` | How fast bodies take on the flow's speed, per second |
| `turn_drag` | `float` | `0.0f` | How fast turning dies away, per second |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | The physics layers it acts on |
| `smash` | `float` | `0.0f` | Breaks breakable things inside whose strength is no more than this, in newton seconds |
| `by_mass` | `bool` | `true` | Push and pull give every body the same acceleration; off gives the same force |

### force_zone_2d

A part of the 2D world that pushes, draws or floats

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `ZONE_PUSH` | What it does to the bodies inside |
| `push` | `vector2` | `{ 0.0f , 10.0f }` | For push, the force, turned with the entity |
| `pull` | `float` | `10.0f` | For draw, the force toward the entity; below 0 drives away |
| `near` | `float` | `1.0f` | For draw, the distance at which the pull is full, in units; it eases to nothing at the middle |
| `fade` | `uint32_t` | `ZONE_FADE_NONE` | For draw, how the pull falls off farther out than near |
| `density` | `float` | `2.0f` | For water, kilograms a square unit; lighter bodies float |
| `flow` | `vector2` |  | How fast the air or water itself moves, turned with the entity; drag carries bodies along |
| `drag` | `float` | `0.0f` | How fast bodies take on the flow's speed, per second |
| `turn_drag` | `float` | `0.0f` | How fast turning dies away, per second |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | The physics layers it acts on |
| `by_mass` | `bool` | `true` | Push and pull give every body the same acceleration; off gives the same force |

### joint_2d

Joins two bodies in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `body` | `entity` |  | The body it holds; none for the entity it is on |
| `to` | `entity` |  | The body it is joined to; none for the world |
| `kind` | `uint32_t` | `JOINT_2D_PIN` | What it leaves free |
| `anchor` | `vector2` |  | Where the two meet, in the frame of the entity the joint is on |
| `axis` | `vector2` | `{ 0.0f , 1.0f }` | The direction a slider moves or a wheel's spring works |
| `far_end` | `vector2` |  | The other end of a distance, spring, pull or follow, in the frame of the other body or in the world |
| `collide` | `bool` | `false` | The two bodies still collide with each other |
| `limited` | `bool` | `false` | Keeps the free motion between lower and upper |
| `motor` | `bool` | `false` | Drives the free motion |
| `broken` | `bool` | `false` | Set when it breaks; turn it off to join the bodies again where they are |
| `exact` | `bool` | `false` | Solves it together with the exact joints it is linked to, so long chains and heavy loads neither stretch nor sag |
| `lower` | `float` | `0.0f` | The least it may go: degrees for turning, units for moving |
| `upper` | `float` | `0.0f` | The most it may go: degrees for turning, units for moving |
| `motor_speed` | `float` | `0.0f` | Degrees or units a second |
| `motor_strength` | `float` | `100.0f` | The most the motor pushes, in newton meters or newtons; for pull, rub and follow, the most they pull with in newtons |
| `length` | `float` | `- 1.0f` | The length a distance or spring holds; -1 for the length it is made with |
| `hertz` | `float` | `2.0f` | How stiff a spring, pull, follow or wheel is |
| `damping` | `float` | `0.5f` | How fast a spring settles; 1 without swinging past |
| `teeth` | `vector2` | `{ 1.0f , 1.0f }` | The teeth of a gear's two wheels |
| `strength` | `float` | `0.0f` | The force that breaks it, in newtons; 0 never breaks |
| `turn_strength` | `float` | `0.0f` | The torque that breaks it, in newton meters; 0 never breaks |
| `angle` | `float` | `0.0f` | For follow, the angle it is turned to, in degrees from the other body or the world |
| `turn_most` | `float` | `10.0f` | The most a rub or follow turns with, in newton meters; 0 leaves turning free |
| `force` | `float` | `0.0f` | The force it carries, in newtons |
| `torque` | `float` | `0.0f` | The torque it carries, in newton meters |
| `moved` | `float` | `0.0f` | How far it has turned in degrees, or slid or stretched |

### joint_axes_3d

What a `joint_3d` of the kind per axis does with each axis

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `move_side` | `uint32_t` | `AXIS_HELD` | Moving along side |
| `move_across` | `uint32_t` | `AXIS_HELD` | Moving across side and the axis |
| `move_along` | `uint32_t` | `AXIS_HELD` | Moving along the axis |
| `turn_side` | `uint32_t` | `AXIS_LOOSE` | Turning about side |
| `turn_across` | `uint32_t` | `AXIS_LOOSE` | Turning across side and the axis |
| `turn_along` | `uint32_t` | `AXIS_LOOSE` | Turning about the axis |
| `lower` | `vector3` |  | The least a ranged move may go, in meters |
| `upper` | `vector3` |  | The most a ranged move may go, in meters |
| `target` | `vector3` |  | Where the springs draw to, in meters |
| `hertz` | `vector3` |  | How stiff the spring of each move is; 0 for none |
| `damping` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | How fast each spring settles; 1 without swinging past |
| `strength` | `vector3` |  | The most each spring pushes, in newtons; 0 for no limit |

### joint_pose_3d

A motor that turns a joint to a pose

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `quaternion` |  | The turn to hold, from where the joint was made |
| `spin` | `vector3` |  | How fast the target itself turns, in radians a second |
| `hertz` | `float` | `4.0f` | How stiffly it holds |
| `damping` | `float` | `1.0f` | How fast it settles; 1 without swinging past |
| `strength` | `float` | `0.0f` | The most it turns with, in newton meters; 0 for no limit |

### servo

Drives a joint to an angle or a place, as in a robot

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `target` | `float` | `0.0f` | Where to hold the joint: degrees for a hinge, meters or units for a slider |
| `speed` | `float` | `0.0f` | How fast it goes there, in degrees or meters a second; 0 for at once |
| `hertz` | `float` | `4.0f` | How stiffly it holds, whatever weight hangs on it |
| `damping` | `float` | `1.0f` | How fast it settles; 1 without swinging past |
| `strength` | `float` | `0.0f` | The most it pushes, in newton meters or newtons; 0 for no limit |
| `lift` | `bool` | `true` | Carries the weight beyond the joint, so it does not sag |
| `started` | `bool` | `false` | Set once it has begun from where the joint was |
| `goal` | `float` | `0.0f` | Where it is holding the joint now, on its way to target |

### servo_reach

Drives a chain of servos so that its end reaches a target

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `to` | `entity` |  | The entity to reach for; none for a place in the world |
| `goal` | `vector3` |  | The place to reach, in the frame of the entity it reaches for or in the world |
| `tip` | `vector3` |  | The point of this part that should get there |
| `on` | `bool` | `true` | Sets the targets of the servos between this part and the first one that is fixed |
| `turns` | `bool` | `false` | Also turns this part as the entity it reaches for is turned |
| `left` | `float` | `0.0f` | How far the tip is from its goal, in meters or units |

### joint_break

The event of a joint or a rope that breaks

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `joint` | `entity` |  | The entity with the joint or the rope |
| `force` | `float` | `0.0f` | The force on it, in newtons |
| `torque` | `float` | `0.0f` | The torque on it, in newton meters |

### break_hold

Where a thing that can break is fixed

| Value | What it does |
| --- | --- |
| `BREAK_LOOSE` | Nowhere |
| `BREAK_BOTTOM` | At the bottom |
| `BREAK_TOP` | At the top |
| `BREAK_SIDES` | At the sides |
| `BREAK_ROUND` | All round |

### breakable_3d

Lets a thing break into pieces

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `pieces` | `int32_t` | `24` | The pieces it can break into (2.0 to 256.0) |
| `seed` | `uint32_t` | `1` | Another number breaks it another way |
| `crowd` | `float` | `0.0f` | How much the pieces crowd around the first hit, as in glass: 0 cuts it beforehand, anything more when it is hit (0.0 to 1.0) |
| `strength` | `float` | `50.0f` | The hit it withstands, in newton seconds: 10 kg at 5 m/s hit with 50 |
| `reach` | `float` | `0.5f` | How far from a hit, in meters, half of it arrives; harder hits break more off |
| `hold` | `uint32_t` | `BREAK_BOTTOM` | Where a static thing is fixed; pieces no longer joined to it there fall |
| `density` | `float` | `2000.0f` | What the pieces of a static thing weigh, in kilograms a cubic meter; a moving one shares out its mass |
| `keep` | `float` | `0.0f` | Seconds until loose pieces shrink away; 0 keeps them |
| `inside_color` | `vector4` | `{ 0.6f , 0.6f , 0.6f , 1.0f }` | The color of the broken sides |
| `inside` | `text` |  | The picture on the broken sides, a meter wide |
| `cuts` | `text` |  | How it was cut in the Cuts view, one cut after another; with any, pieces, seed and crowd are not used |

### break_3d

The event of a thing that breaks

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `whole` | `entity` |  | The entity that broke |
| `by` | `entity` |  | What hit it |
| `point` | `vector3` |  | Where |
| `impulse` | `float` | `0.0f` | How hard, in newton seconds |
| `loose` | `int32_t` | `0` | How many pieces came loose |

### voxels_3d

A volume of small cells that can be cut, filled and shot to pieces

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kinds` | `text` |  | A .cells file that says what the cells can be made of; empty uses the engine's own kinds |
| `start` | `buffer < uint8_t >` |  | Kept by the editor: the cells it starts with; none fills it with one kind |
| `cells` | `buffer < uint8_t >` |  | Kept by the engine: the cells as they are now |
| `size` | `vector3` | `{ 4.0f , 3.0f , 0.5f }` | How large it is, in meters, around its middle |
| `cell` | `float` | `0.1f` | How wide a cell is, in meters; at most 1024 fit along a side |
| `kind` | `uint32_t` | `1` | The kind it is filled with, counted from 1 in the order of the kinds; 0 leaves it empty (0.0 to 255.0) |
| `hold` | `uint32_t` | `BREAK_BOTTOM` | Where a still one is fixed; cells no longer joined to it there fall |
| `keep` | `int32_t` | `8` | The fewest cells a loose piece needs to fall as a body; smaller ones are gone at once |
| `most` | `int32_t` | `64` | The most loose pieces of it at a time; the ones that have been loose longest go first |
| `since` | `int64_t` | `0` | Kept by the engine: the tick it came loose at; 0 for a whole one |
| `from` | `entity` |  | Kept by the engine: the volume it came off |

### carve_form

What a cut takes, or what is filled

| Value | What it does |
| --- | --- |
| `CARVE_BALL` | A ball of `radius` around `at` |
| `CARVE_BOX` | A box around `at`, `half` its size to each side |
| `CARVE_CAPSULE` | The way a ball of `radius` takes from `at` to `to` |

### carve_3d

Send this event to cut a voxel volume

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `into` | `entity` |  | The volume to cut; none cuts every one it reaches |
| `at` | `vector3` |  | The middle of the cut in the world, or one end of a capsule |
| `to` | `vector3` |  | The other end of a capsule |
| `turn` | `vector4` | `{ 0.0f , 0.0f , 0.0f , 1.0f }` | How a box is turned |
| `half` | `vector3` | `{ 0.5f , 0.5f , 0.5f }` | Half the size of a box, in meters |
| `radius` | `float` | `0.5f` | The radius of a ball or capsule, in meters |
| `shape` | `uint32_t` | `CARVE_BALL` | What is cut out |
| `power` | `float` | `0.0f` | How hard it cuts, in newton seconds, falling to nothing at the rim of a ball or capsule; cells stronger than that stay. 0 cuts them all |

### fill_3d

Send this event to fill a voxel volume

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `into` | `entity` |  | The volume to fill; none fills every one it reaches |
| `at` | `vector3` |  | The middle of the filling in the world, or one end of a capsule |
| `to` | `vector3` |  | The other end of a capsule |
| `turn` | `vector4` | `{ 0.0f , 0.0f , 0.0f , 1.0f }` | How a box is turned |
| `half` | `vector3` | `{ 0.5f , 0.5f , 0.5f }` | Half the size of a box, in meters |
| `radius` | `float` | `0.5f` | The radius of a ball or capsule, in meters |
| `shape` | `uint32_t` | `CARVE_BALL` | What is filled |
| `kind` | `uint32_t` | `1` | The kind its cells become, counted from 1 |

### carved_3d

The event of a voxel volume that was cut

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `from` | `entity` |  | The volume that lost cells |
| `middle` | `vector3` |  | The middle of the cells that are gone, in the world |
| `cells` | `int32_t` | `0` | How many cells are gone, without those of loose pieces |
| `loose` | `int32_t` | `0` | How many pieces came loose as bodies |
| `weight` | `float` | `0.0f` | What the cells that are gone weighed, in kilograms |

### take_after

What a `take_3d` does at its end

| Value | What it does |
| --- | --- |
| `TAKE_STAY` | Stays as it lies |
| `TAKE_AGAIN` | Plays again |
| `TAKE_RETURN` | Goes back the way it came |
| `TAKE_LET_GO` | Goes on as ordinary physics |

### take_3d

Plays recorded physics

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `take` | `text` |  | A recording of this entity and what is below it |
| `start` | `float` | `0.0f` | Where in the take it begins, in seconds |
| `end` | `float` | `0.0f` | Where it ends, in seconds; 0 plays to the end of the take |
| `speed` | `float` | `1.0f` | 1 is as it was recorded, 0.5 half as fast, -1 backward |
| `after` | `uint32_t` | `TAKE_STAY` | At its end: stays as it is, plays again, returns the way it came, or is let go to the physics |
| `at` | `float` | `0.0f` | Where in the take it is, in seconds |
| `playing` | `bool` | `true` | Whether it plays; off holds it still |
| `begun` | `bool` | `false` | Set once it plays; clear it to play from the beginning |
| `back` | `bool` | `false` | On its way back |
| `jumped` | `bool` | `false` | It began again in this tick |
| `place` | `vector3d` |  | Where it stood when it began |

### take_event

The event of a `take_3d` that reaches its end

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `one` | `entity` |  | The take that came to its end |
| `at` | `float` | `0.0f` | The second it is at |

### walker_key

The keys of a `walker_order`, one bit each

| Value | What it does |
| --- | --- |
| `WALKER_JUMP` | Jump |
| `WALKER_CROUCH` | Crouch |
| `WALKER_DROP` | Drop through a floor that lets things up from below |

### walker_moment

What a `walker_event` tells

| Value | What it does |
| --- | --- |
| `WALKER_LEFT` | It stepped off the ground |
| `WALKER_JUMPED` | It jumped |
| `WALKER_LANDED` | It landed |
| `WALKER_BUMPED` | It ran into something |
| `WALKER_SWIM_BEGAN` | It began to swim |
| `WALKER_SWIM_ENDED` | It stopped swimming |
| `WALKER_CLIMB_BEGAN` | It began to climb |
| `WALKER_CLIMB_ENDED` | It stopped climbing |

### walker_order

What a `walker` should do from one moment of the tick on. `walker_steer` fills these in

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `wish` | `vector3` |  | The velocity it wants |
| `at` | `float` | `0.0f` | When in the tick, from 0 to 1 |
| `keys` | `uint32_t` | `0` | The keys held, of `walker_key` |

### walker

Moves a character: walking, jumping, crouching, steps, slopes, swimming and ladders

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `radius` | `float` | `0.35f` | The capsule's radius, in meters |
| `height` | `float` | `1.8f` | The capsule's full height standing, in meters |
| `crouch_height` | `float` | `1.2f` | The capsule's full height crouched, in meters |
| `step` | `float` | `0.35f` | The highest step it walks up or down without leaving the ground, in meters |
| `slope` | `float` | `50.0f` | The steepest ground it stands on, in degrees |
| `speed` | `float` | `5.0f` | Meters a second |
| `crouch_speed` | `float` | `2.5f` | Meters a second while crouched |
| `acceleration` | `float` | `50.0f` | How fast it reaches the wished speed on the ground |
| `braking` | `float` | `50.0f` | How fast it stops |
| `air_acceleration` | `float` | `10.0f` | How fast it turns in the air |
| `jump_height` | `float` | `1.0f` | How high its feet rise, in meters |
| `late_jump` | `float` | `0.1f` | Seconds after walking off an edge in which a jump still counts |
| `early_jump` | `float` | `0.1f` | Seconds before landing in which a jump is remembered |
| `gravity_scale` | `float` | `1.0f` | 0 floats, 2 falls twice as hard |
| `mass` | `float` | `80.0f` | How hard it pushes the bodies it walks into, in kilograms |
| `swim_speed` | `float` | `2.0f` | Meters a second in water |
| `swim_acceleration` | `float` | `8.0f` | How fast it reaches the wished speed in water |
| `swim_braking` | `float` | `10.0f` | How fast water stops it |
| `swim_rise` | `float` | `0.6f` | Meters a second it drifts up with no wish up or down |
| `swim_depth` | `float` | `0.75f` | The share of its height under water when it floats; deeper water makes it swim (0.05000000074505806 to 1.0) |
| `swim_jump_height` | `float` | `1.6f` | How high its feet rise in a jump out of the water, in meters |
| `climb_speed` | `float` | `2.5f` | Meters a second on a ladder |
| `climb_acceleration` | `float` | `25.0f` | How fast it reaches the wished speed on a ladder, and stops there |
| `climb_jump_speed` | `float` | `3.0f` | Meters a second away from the ladder in a jump off it |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | The physics layers it collides with |
| `wish` | `vector3` |  | Where it should go, 1 long for full speed; up and down count in water and on ladders |
| `jump` | `bool` | `false` | Jumps at the start of the next tick |
| `crouch` | `bool` | `false` | Crouches while on |
| `grounded` | `bool` | `false` | Whether it stands on the ground |
| `crouched` | `bool` | `false` | Whether it is crouching now |
| `drop` | `bool` | `false` | Falls through one-way ground while on |
| `swimming` | `bool` | `false` | Whether it swims |
| `climbing` | `bool` | `false` | Whether it climbs |
| `velocity` | `vector3d` |  | Meters a second; written every tick |
| `stands_on` | `entity` |  | What it stands on |
| `ground` | `vector3` |  | The way the ground under it faces |
| `carry` | `vector3` |  | How far an animation moves it in the next tick, in meters |
| `carried` | `float` | `0.0f` | The share of its own walking that `carry` replaces, from 0 to 1 |

### walker_event

The event of a walker that jumps, lands, bumps, swims or climbs

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `walker` | `entity` |  | The walker |
| `other` | `entity` |  | What it touched |
| `point` | `vector3` |  | Where |
| `normal` | `vector3` |  | The way the surface faces there |
| `speed` | `float` | `0.0f` | How fast it went |
| `fraction` | `float` | `0.0f` | How far through the tick it happened, from 0 to 1 |
| `kind` | `uint32_t` | `WALKER_LEFT` | What happened, one of `walker_moment` |

### thrown

A thing that flies as thrown, such as a grenade or a ball

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `velocity` | `vector3d` |  | Meters a second; written back every tick |
| `spin` | `vector3` |  | Radians a second about each axis; does not bend the path |
| `moment` | `float` | `0.0f` | How far through its first tick it is let go, 0 to 1 |
| `radius` | `float` | `0.1f` | The ball's radius, in meters |
| `gravity_scale` | `float` | `1.0f` | 0 flies straight |
| `bounce` | `float` | `0.4f` | The part of its speed a bounce gives back |
| `friction` | `float` | `0.3f` | How hard surfaces hold it |
| `rest_speed` | `float` | `0.3f` | A bounce slower than this slides on instead |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | The physics layers it meets |
| `thrower` | `entity` |  | An entity it passes through |
| `ground` | `vector3` |  | The way the surface it slides or rests on faces |
| `sliding` | `bool` | `false` | Whether it slides or rolls along a surface |
| `resting` | `bool` | `false` | Whether it has come to rest |

### thrown_event

The event of a thrown thing that touches something

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `thrown` | `entity` |  | The thrown thing |
| `other` | `entity` |  | What it touched |
| `point` | `vector3` |  | Where |
| `normal` | `vector3` |  | The way the surface faces there |
| `speed` | `float` | `0.0f` | How fast it came |
| `fraction` | `float` | `0.0f` | How far through the tick it happened, from 0 to 1 |
| `rested` | `bool` | `false` | Whether it has come to rest |

### physics_settings

The project's physics, which a system may change

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `gravity` | `vector3` | `{ 0.0f , - 9.81f , 0.0f }` | Gravity in 3D, in meters a second squared |
| `gravity_2d` | `vector2` | `{ 0.0f , - 9.81f }` | Gravity in 2D |
| `substeps` | `int32_t` | `4` | How many steps each tick is solved in |
| `debris` | `int32_t` | `1000` | The most loose pieces of broken things at once; the oldest go first. 0 for no limit |
| `layers` | `uint32_t [ 32 ]` | `{ 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu , 0xFFFFFFFFu }` | For each layer, the layers it touches, one bit each |

### scene_physics

Gravity and substeps of one scene, used in place of the game's while the scene is open

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `gravity` | `vector3` | `{ 0.0f , - 9.81f , 0.0f }` | The pull on 3D bodies while this scene is open, in meters a second squared |
| `gravity_2d` | `vector2` | `{ 0.0f , - 9.81f }` | The pull on 2D bodies and falling grains while this scene is open |
| `substeps` | `int32_t` | `0` | How many steps each tick is solved in; 0 keeps the game's own number (0.0 to 16.0) |

### hit

What a ray or a shape met

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `entity` |  | The entity |
| `point` | `vector3` |  | Where it was met |
| `normal` | `vector3` |  | The way its surface faces there |
| `distance` | `float` | `0.0f` | How far along the line it is |
| `surface` | `uint32_t` | `0` | The surface's name as a number, to compare with `event_key` |

### part_hit

What `rays.cast_parts` met on a character

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `entity` |  | The character |
| `bone` | `uint32_t` | `0` | The bone's name as a number; `is` compares it |
| `point` | `vector3` |  | Where it was met |
| `normal` | `vector3` |  | The way its surface faces there |
| `distance` | `float` | `0.0f` | How far along the line it is |

| Method | What it does |
| --- | --- |
| `bool is ( const char* name )` | Whether it is the bone with this name |

### probe

One ray of `rays.many`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `flat` | `bool` | `false` | Whether it is in 2D |
| `sensors` | `bool` | `false` | Whether it also meets sensors |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | The layers it meets, one bit each |
| `from` | `vector3` |  | Where it begins |
| `direction` | `vector3` |  | Which way it goes |
| `distance` | `float` | `0.0f` | How far it goes |
| `ignore` | `entity` |  | An entity it passes through |
| `seer` | `entity` |  | The player whose view of the others counts, in a network game |
| `moment` | `float` | `0.0f` | How far through the tick it is cast, from 0 to 1 |

### passage

One thing a line goes through, from `rays.through_3d` or `through_2d`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `entity` |  | The entity |
| `enter` | `vector3` |  | Where the line goes in |
| `enter_normal` | `vector3` |  | The way the surface faces there |
| `leave` | `vector3` |  | Where the line comes out |
| `leave_normal` | `vector3` |  | The way the surface faces there |
| `from` | `float` | `0.0f` | How far along the line it goes in |
| `to` | `float` | `0.0f` | How far along the line it comes out |
| `surface` | `uint32_t` | `0` | The surface's name as a number, to compare with `event_key` |
| `starts_inside` | `bool` | `false` | Whether the line begins inside it |
| `ends_inside` | `bool` | `false` | Whether the line ends inside it |

| Method | What it does |
| --- | --- |
| `float thickness ( )` | How far the line runs inside it |

## placement.h

### position

Where an entity is in 3D, in meters. Under a parent it counts from the parent

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `value` | `vector3d` |  | The place |

### rotation

How an entity is turned in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `value` | `quaternion` |  | The turn |

### scale

How large an entity is in 3D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `value` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | The size along each axis; 1 is as made |

### position_2d

Where an entity is in 2D. Under a parent it counts from the parent

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `value` | `vector2d` |  | The place |

### follow_turn

How a `follow` turns its entity

| Value | What it does |
| --- | --- |
| `FOLLOW_KEEP` | Not at all |
| `FOLLOW_COPY` | Like the targets |
| `FOLLOW_FACE` | To face the targets |

### follow

Keeps an entity beside, turned like or facing up to four others

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `targets` | `entity [ LATHE_FOLLOW_TARGETS ]` |  | What this follows; with more than one it goes between them by their weights |
| `weights` | `float [ LATHE_FOLLOW_TARGETS ]` | `{ 1.0f , 1.0f , 1.0f , 1.0f }` | How much each target counts beside the others |
| `amount` | `float` | `1.0f` | 1 follows all the way, 0 stays at rest, and between is a mix of both (0.0 to 1.0) |
| `turn` | `uint32_t` | `FOLLOW_KEEP` | Keep its own turn, copy the targets' turn, or face them |
| `place` | `bool` | `true` | Follow where the targets are |
| `size` | `bool` | `false` | Follow how large the targets are |
| `carried` | `bool` | `true` | The offset turns with the target, as if this were attached to it |
| `along_x` | `bool` | `true` | Follow along the world's x axis |
| `along_y` | `bool` | `true` | Follow along the world's y axis |
| `along_z` | `bool` | `true` | Follow along the world's z axis |
| `offsets` | `vector3 [ LATHE_FOLLOW_TARGETS ]` |  | How far from each target it stays |
| `twists` | `quaternion [ LATHE_FOLLOW_TARGETS ]` |  | How it is turned from each target; the first is also added when it faces them |
| `sizing` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | Its size as a share of the targets' |
| `front` | `vector3` | `{ 0.0f , 0.0f , - 1.0f }` | The side of its own that faces the targets |
| `up` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | Which way its top points while it faces them |
| `rest_place` | `vector3` |  | Where it is under its parent when the amount is 0 |
| `rest_turn` | `quaternion` |  | How it is turned when the amount is 0 |
| `rest_size` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | How large it is when the amount is 0 |

### switched_off

The tag of an entity that is turned off itself

### resting

The tag of every entity that is off, itself or through one above it

### stays

The tag of an entity that is kept when another scene opens

### unseen

Takes what the entity draws out of every view while it is there. Add it and remove it to hide and show

### still

Says that an entity never moves; baked light, drawing and navigation go by it, and the log warns when it moves

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `light` | `bool` | `true` | Bake light gives its mesh or model baked light |
| `paths` | `bool` | `true` | Navigation meshes count it |

### placed

Where an entity is in the world, from `family.where`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `position` | `vector3d` |  | The place |
| `rotation` | `quaternion` |  | The turn |
| `scale` | `vector3` | `{ 1.0f , 1.0f , 1.0f }` | The size |

### family_facts

An entity's children, from `family.children`, for a `for` loop

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `parent` | `entity` |  | The entity they are under |
| `children` | `const entity*` | `nullptr` | The first child |
| `count` | `int32_t` | `0` | How many there are |

### rotation_2d

How an entity is turned in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `angle` | `float` | `0.0f` | The angle in radians, counted to the left |

### scale_2d

How large an entity is in 2D

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `value` | `vector2` | `{ 1.0f , 1.0f }` | The size along each axis; 1 is as made |

### shape_2d_kind

What a `shape_2d` draws

| Value | What it does |
| --- | --- |
| `SHAPE_2D_BOX` | A box |
| `SHAPE_2D_CIRCLE` | A circle |

## powers.h

### stat

One number of a character that goes up and down, such as health

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `uint32_t` | `0` | Its name, as `event_key` |
| `now` | `float` | `0.0f` | What it is now |
| `most` | `float` | `0.0f` | What it is at most |
| `gain` | `float` | `0.0f` | How much comes back in a second, below 0 for how much is lost |
| `rest` | `float` | `0.0f` | Seconds after a loss until it starts to come back |
| `wait` | `float` | `0.0f` | Seconds left until it comes back |

### stats

Up to 8 numbers of a character, such as health, mana and stamina

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `list` | `stat [ LATHE_STATS ]` | `{ }` | The numbers |

| Method | What it does |
| --- | --- |
| `stat* find ( name_key what )`<br>`const stat* find ( name_key what )` | The number with a name, or none |
| `bool has ( name_key what )` | Whether there is a number with that name |
| `bool set ( name_key what, float most, float gain, float rest )` | Makes a number, full at first, or changes how much it is at most and how it comes back |
| `float get ( name_key what, float fallback )` | What a number is now |
| `float share ( name_key what )` | What a number is now as a share of the most, from 0 to 1 |
| `float change ( name_key what, float amount )` | Adds to a number between 0 and the most, and gives how much it really changed |
| `bool spend ( name_key what, float amount )` | Takes an amount off; false and nothing taken when there is less |

### effect_how

What an `effect` does

| Value | What it does |
| --- | --- |
| `EFFECT_MARK` | Nothing by itself; the game asks whether it is there, as for stunned |
| `EFFECT_ADD` | Adds to what `changed` gives |
| `EFFECT_TIMES` | Multiplies what `changed` gives |
| `EFFECT_FLOW` | Changes a number of `stats` as time goes on, such as poison |

### effect_rule

Describes an effect to give

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `uint32_t` | `0` | The effect's name, as `event_key` |
| `what` | `uint32_t` | `0` | What it changes, as `event_key` |
| `how` | `uint32_t` | `EFFECT_MARK` | What it does, one of `effect_how` |
| `amount` | `float` | `0.0f` | How much: added, multiplied by, or in a second or each `every` for a flow |
| `seconds` | `float` | `0.0f` | How long it stays; 0 until it is dropped |
| `every` | `float` | `0.0f` | For a flow: seconds between two changes; 0 changes all the time |
| `most` | `int32_t` | `1` | How many times it adds up when given again |

### effect

An effect that is on an entity now

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `name` | `uint32_t` | `0` | The effect's name, as `event_key` |
| `what` | `uint32_t` | `0` | What it changes, as `event_key` |
| `how` | `uint32_t` | `EFFECT_MARK` | What it does, one of `effect_how` |
| `amount` | `float` | `0.0f` | How much each count of it does |
| `left` | `float` | `0.0f` | Seconds left, or below 0 until it is dropped |
| `every` | `float` | `0.0f` | For a flow: seconds between two changes |
| `next` | `float` | `0.0f` | For a flow: seconds until the next change |
| `count` | `int32_t` | `0` | How many times it was given; 0 when this place is free |

### effects

Up to 16 effects on an entity, such as burning, slowed or blessed

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `list` | `effect [ LATHE_EFFECTS ]` | `{ }` | The effects |

| Method | What it does |
| --- | --- |
| `int32_t find ( name_key name )` | The place of an effect, or -1 |
| `bool has ( name_key name )` | Whether an effect is on it |
| `bool give ( const effect_rule& rule )` | Gives an effect, or starts its time again and counts it once more |
| `void drop ( name_key name )` | Takes an effect off |
| `float changed ( name_key what, float value )` | A value with everything on it that adds and multiplies |

### ability_state

Where an ability is

| Value | What it does |
| --- | --- |
| `ABILITY_READY` | It is not being used |
| `ABILITY_BEGINS` | It was used since the last tick |
| `ABILITY_CASTS` | It winds up |
| `ABILITY_STRIKES` | It strikes, for one tick |
| `ABILITY_LASTS` | It goes on after the strike |

### attack_shape

What an attack reaches

| Value | What it does |
| --- | --- |
| `ATTACK_LINE` | Everything along a line, as a shot |
| `ATTACK_BALL` | Everything around it, as an explosion |
| `ATTACK_ARC` | A slice in front, as a swing |
| `ATTACK_BOX` | A box in front, as a thrust |

### attack_order

Whom an attack takes first

| Value | What it does |
| --- | --- |
| `ATTACK_NEAREST` | The nearest |
| `ATTACK_FARTHEST` | The farthest |
| `ATTACK_FRONT` | The one closest to the middle of its aim |
| `ATTACK_LEAST` | The one with the lowest score |
| `ATTACK_MOST` | The one with the highest score |

### attack_rule

Describes how an attack picks what it hits

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `ATTACK_ARC` | What it reaches: a line, a ball around it, a slice in front of it or a box in front of it |
| `reach` | `float` | `2.0f` | How far it reaches; the radius of a ball or a slice |
| `wide` | `float` | `90.0f` | Degrees of a slice, or the width of a box |
| `tall` | `float` | `2.0f` | The height of a slice or a box in 3D |
| `ahead` | `float` | `0.0f` | How far in front the shape starts |
| `lift` | `float` | `1.0f` | How far above its place a target is aimed at, in 3D |
| `order` | `uint32_t` | `ATTACK_NEAREST` | Whom it takes first when there are more than most |
| `most` | `int32_t` | `8` | How many it hits at most |
| `layers` | `uint32_t` | `0xFFFFFFFFu` | A mask of the collider layers it hits |
| `hides` | `uint32_t` | `1` | A mask of the collider layers one can hide behind; 0 goes through walls |

### ability_rule

Describes an ability

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `cast` | `float` | `0.0f` | Seconds it winds up before it strikes |
| `lasts` | `float` | `0.0f` | Seconds it goes on after the strike |
| `rest` | `float` | `0.0f` | Seconds until a use comes back |
| `charges` | `int32_t` | `1` | How many uses there are before it has to rest |
| `cost_of` | `uint32_t` | `0` | The number of `stats` it costs, as `event_key` |
| `cost` | `float` | `0.0f` | How much of it |
| `blocked` | `uint32_t` | `0` | The effect that keeps it from being used, as `event_key` |

### ability

An ability an entity knows

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `uint32_t` | `0` | Its name, as `event_key` |
| `state` | `uint32_t` | `ABILITY_READY` | Where it is, one of `ability_state` |
| `time` | `float` | `0.0f` | Seconds in this state |
| `cast` | `float` | `0.0f` | Seconds it winds up |
| `lasts` | `float` | `0.0f` | Seconds it goes on |
| `rest` | `float` | `0.0f` | Seconds until a use comes back |
| `left` | `float` | `0.0f` | Seconds until the next use comes back |
| `used` | `int32_t` | `0` | How many uses are resting |

### abilities

Up to 8 abilities of an entity, with their times

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `list` | `ability [ LATHE_ABILITIES ]` | `{ }` | The abilities |

| Method | What it does |
| --- | --- |
| `ability* find ( name_key what )`<br>`const ability* find ( name_key what )` | The ability with a name, or none |
| `bool knows ( name_key what )` | Whether it knows an ability |
| `bool learn ( name_key what )` | Teaches it an ability; false when all 8 are taken |
| `void forget ( name_key what )` | Takes an ability away |
| `bool busy ( )` | Whether any ability is being used |
| `bool ready ( name_key what, const ability_rule& rule, const stats* from, const effects* on )` | Whether an ability can be used now |
| `bool use ( name_key what, const ability_rule& rule, stats* from, const effects* on )` | Uses an ability and pays for it; false when it cannot be used now |
| `void stop ( name_key what )` | Breaks an ability off; it still has to rest |
| `bool casts ( name_key what )` | Whether an ability winds up |
| `bool strikes ( name_key what )` | Whether an ability strikes on this tick |
| `bool lasts ( name_key what )` | Whether an ability strikes or goes on |
| `float share ( name_key what )` | How much of its rest is left, from 1 to 0 |

## quests.h

### facts

Up to 32 numbers a story remembers, such as whether two characters met

| Method | What it does |
| --- | --- |
| `float get ( name_key what, float fallback )` | What a fact is, or `fallback` when it was never set |
| `bool on ( name_key what )` | Whether a fact is not zero |
| `bool set ( name_key what, float value )` | Sets a fact; false when all 32 are taken |
| `bool add ( name_key what, float amount )` | Adds to a fact |
| `void forget ( name_key what )` | Forgets a fact |
| `bool holds ( const char* words )` | Whether everything in a line of words is true, such as `met, !angry, coins >= 5` |
| `void learn ( const char* words )` | Does what a line of words says, such as `met, angry = 0, coins += 5` |

### quest_state

Where a quest is

| Value | What it does |
| --- | --- |
| `QUEST_NONE` | It was never taken |
| `QUEST_OPEN` | It goes on |
| `QUEST_READY` | Its goals are met and it waits to be handed in |
| `QUEST_DONE` | It is done |
| `QUEST_FAILED` | It failed |

### quest

A quest an entity has taken

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `what` | `uint32_t` | `0` | Its name, as `event_key` |
| `state` | `uint32_t` | `QUEST_NONE` | Where it is, one of `quest_state` |
| `left` | `float` | `0.0f` | Seconds left to do it, or 0 without a limit |
| `hands_in` | `bool` | `false` | Whether it waits to be handed in |
| `words` | `uint32_t [ LATHE_QUEST_GOALS ]` | `{ }` | The words its goals count, as `event_key` |
| `goals` | `int32_t [ LATHE_QUEST_GOALS ]` | `{ }` | How many of each word it takes |
| `counts` | `int32_t [ LATHE_QUEST_GOALS ]` | `{ }` | How many there were |

| Method | What it does |
| --- | --- |
| `void aim ( const char* at )` | Reads goals such as `wolf 3, herb 5` |
| `bool met ( )` | Whether all goals are met |

### quests

Up to 16 quests of an entity. They count the words that deeds, pickups and game code send

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `own` | `bool` | `false` | On counts only the words this entity sent itself; off counts everybody's |
| `shown` | `uint32_t` | `0` | The quest to show, as `event_key`; the first open one unless the game picks another |
| `list` | `quest [ LATHE_QUESTS ]` | `{ }` | The quests |

| Method | What it does |
| --- | --- |
| `quest* find ( name_key what )`<br>`const quest* find ( name_key what )` | The quest with a name, or none |
| `uint32_t state ( name_key what )` | Where a quest is, one of `quest_state` |
| `bool open ( name_key what )` | Whether a quest was taken and is not over |
| `bool done ( name_key what )` | Whether a quest is done |
| `bool take ( name_key what, const row& from )` | Takes a quest as a row of a table describes it; false when it was taken before |
| `void count ( name_key word, int32_t amount )` | Counts a word for every open quest |
| `bool hand_in ( name_key what )` | Hands in a quest whose goals are met; it is done on the next tick |
| `void fail ( name_key what )` | Ends a quest that is not over as failed |
| `void forget ( name_key what )` | Forgets a quest, so that it can be taken again |

## rays.h

### rays

A parameter of any system: asks what is in the way. `layers` picks the layers that count, one bit each, and `ignore` is passed through

| Method | What it does |
| --- | --- |
| `bool cast_2d ( vector2 from, vector2 direction, float distance, hit& out, uint32_t layers, entity ignore )` | The first thing along a line in 2D |
| `bool cast_3d ( vector3 from, vector3 direction, float distance, hit& out, uint32_t layers, entity ignore )` | The first thing along a line in 3D |
| `bool cast_3d_seen_by ( entity seer, vector3 from, vector3 direction, float distance, hit& out, uint32_t layers, entity ignore, float moment )` | The same with everyone where that player saw them, for shots in a network game |
| `void many ( const probe* list, int32_t count, hit* hits )` | Casts a list of rays at once, faster than one by one |
| `bool sweep_3d ( const collider_3d& shape, vector3 from, quaternion turn, vector3 direction, float distance, hit& out, uint32_t layers, entity ignore )` | The first thing a shape meets when moved along a line in 3D |
| `bool sweep_2d ( const collider_2d& shape, vector2 from, float angle, vector2 direction, float distance, hit& out, uint32_t layers, entity ignore )` | The first thing a shape meets when moved along a line in 2D |
| `int32_t touching_3d ( const collider_3d& shape, vector3 from, quaternion turn, hit* hits, int32_t most, uint32_t layers, entity ignore )` | Everything a shape touches in 3D; gives how many |
| `int32_t touching_2d ( const collider_2d& shape, vector2 from, float angle, hit* hits, int32_t most, uint32_t layers, entity ignore )` | Everything a shape touches in 2D; gives how many |
| `bool nearest_3d ( vector3 from, float distance, hit& out, uint32_t layers, entity ignore )` | The nearest thing within a distance in 3D |
| `bool nearest_2d ( vector2 from, float distance, hit& out, uint32_t layers, entity ignore )` | The nearest thing within a distance in 2D |
| `bool water_3d ( vector3 from, float above, hit& out, uint32_t layers )` | The surface of the water over a place in 3D, looked for up to `above` higher |
| `bool water_2d ( vector2 from, float above, hit& out, uint32_t layers )` | The surface of the water over a place in 2D, looked for up to `above` higher |
| `int32_t through_3d ( vector3 from, vector3 direction, float distance, passage* passages, int32_t most, uint32_t layers, entity ignore, entity seer, float moment )` | Everything along a line in 3D, with where it goes in and out, for shots that go through walls |
| `int32_t through_2d ( vector2 from, vector2 direction, float distance, passage* passages, int32_t most, uint32_t layers, entity ignore )` | Everything along a line in 2D, with where it goes in and out |
| `bool cast_parts ( vector3 from, vector3 direction, float distance, part_hit& out, entity ignore )` | The first body part of a character along a line, such as the head |
| `bool cast_parts_seen_by ( entity seer, vector3 from, vector3 direction, float distance, part_hit& out, float moment )` | The same with everyone where that player saw them |

### random_stream

Random numbers, one after another, from `random.start`

| Method | What it does |
| --- | --- |
| `uint32_t next ( )` | Any whole number of 32 bits |
| `uint32_t below ( uint32_t bound )` | A whole number from 0 up to but not including `bound` |
| `int32_t range ( int32_t least, int32_t most )` | A whole number from `least` to `most`, both included |
| `float unit ( )` | A number from 0 up to but not including 1 |
| `float between ( float least, float most )` | A number between two others |
| `bool chance ( float odds )` | Yes this share of the time, from 0 to 1 |
| `vector2 in_circle ( float radius )` | A place anywhere in a circle around zero |

### tiles

A parameter of any system: reads tile maps

| Method | What it does |
| --- | --- |
| `uint32_t tile_at ( entity map, int32_t x, int32_t y )` | The tile in a cell; 0 is none |
| `bool cell_of ( entity map, vector2 point, int32_t& x, int32_t& y )` | The cell a place in the world is in; no when it is outside the map |
| `bool middle_of ( entity map, int32_t x, int32_t y, vector2& out )` | The middle of a cell, in the world |

## report.h

### report_level

How serious a line of the log is

| Value | What it does |
| --- | --- |
| `DETAIL` | Only of use while looking for something |
| `NOTE` | Good to know |
| `WARNING` | Something is not as it should be, and the game goes on |
| `FAULT` | Something failed |

## rotations.h

### quaternion_around

```cpp
quaternion quaternion_around ( vector3 axis, float turn )
```

A turn about an axis, in radians

### quaternion_between

```cpp
quaternion quaternion_between ( vector3 from, vector3 to )
```

The shortest turn from one direction to another

### quaternion_facing

```cpp
quaternion quaternion_facing ( vector3 forward, vector3 up )
```

The turn that points -z along `forward` with the top toward `up`

## saves.h

### last_crash

The report of the crash that ended the game the last time, a resource

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `report` | `text` |  | The report as text; empty when the last run ended well |

### save_facts

One saved game, from `saves.look`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `slot` | `const char*` | `""` | The name it was saved under |
| `title` | `const char*` | `""` | The title it was given |
| `problem` | `const char*` | `""` | Why it cannot be opened; empty when it can |
| `tick` | `int64_t` | `0` | The tick it was saved in |
| `written` | `int64_t` | `0` | When it was saved |
| `size` | `int64_t` | `0` | Its size, in bytes |

### photo_facts

What is known of the photos of this session, from `photos.look`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `const char*` | `""` | The last photo that was written, with its folder; empty before the first |
| `problem` | `const char*` | `""` | Why the last photo could not be taken; empty when it was |
| `waiting` | `int32_t` | `0` | How many photos are asked for and not written yet |
| `taken` | `int32_t` | `0` | How many photos were written |
| `drawing` | `bool` | `false` | Whether this frame is drawn for a photo, so a game can leave its interface out of it |

## sketching.h

### sketch

A parameter of a system on the tick or in the frame: draws in the world to show what the system does. Left out of shipped games unless the project asks for it

| Method | What it does |
| --- | --- |
| `sketch named ( const char* name )` | The same with a name, to turn it on and off by; without one it is the system's |
| `sketch of ( entity who )` | The same about an entity, to filter by |
| `sketch lasting ( float seconds )` | The same shown for so many seconds; without it until the next tick, or the next frame |
| `sketch colored ( const vector4& color )` | The same in a color; without one each name has its own |
| `sketch over ( )` | The same shown in full through what stands in front of it |
| `bool on ( )` | Whether its name is on, to skip work only a sketch needs |
| `void line ( const sketch_point& from, const sketch_point& to )` | Draws a line |
| `void arrow ( const sketch_point& from, const sketch_point& to )` | Draws a line with a head at its end |
| `void box ( const sketch_point& middle, const vector3& size, const quaternion& turn )`<br>`void box ( const sketch_point& middle, const vector2& size, float angle )` | Draws a box around a middle, or a rectangle with a size of two numbers |
| `void sphere ( const sketch_point& middle, float radius )` | Draws a sphere, or a circle at a 2D place |
| `void text ( const sketch_point& where, const char* words, const kinds&  )` | Draws words above a place. `{}` in them is filled with the values that follow |
| `void graph ( const sketch_point& where, const float* values, int32_t count, float least, float most )` | Draws a curve through numbers in a small frame above a place |

## sound.h

### sound_falloff

How a sound gets quieter with distance

| Value | What it does |
| --- | --- |
| `SOUND_INVERSE` | As in the open: half as loud at twice the distance |
| `SOUND_LINEAR` | Evenly from `near` to `far` |
| `SOUND_SQUARE` | Faster: a quarter as loud at twice the distance |
| `SOUND_CURVE` | By the curve in `levels` |

### sound_3d

A sound that plays at its entity's place

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `clip` | `text` |  | A sound file, a .sounds set of them, or a .tone |
| `volume` | `float` | `1.0f` | How loud, before distance |
| `pitch` | `float` | `1.0f` | Playback speed; 2 is an octave up (0.05 to 8.0) |
| `near` | `float` | `1.0f` | Within this many meters it plays at full volume |
| `far` | `float` | `40.0f` | Beyond this many meters it is silent |
| `loop` | `bool` | `true` | Whether it starts over at its end |
| `playing` | `bool` | `true` | Whether it plays |
| `bus` | `text` |  | The mixer bus it plays through; empty is the master |
| `falloff` | `uint32_t` | `SOUND_INVERSE` | How it fades from near to far; curve follows the graph below |
| `levels` | `curve` |  | The level from the sound on the left to far on the right |
| `cone_inner` | `float` | `360.0f` | Degrees around its front where it plays in full (0.0 to 360.0) |
| `cone_outer` | `float` | `360.0f` | Degrees around its front past which only the cone level is left (0.0 to 360.0) |
| `cone_level` | `float` | `0.0f` | What is heard from behind it (0.0 to 1.0) |
| `doppler` | `float` | `0.0f` | How much motion bends its pitch; 1 is as in life |
| `priority` | `int32_t` | `0` | When more play than the mixer has room for, the lowest go quiet first |
| `speed` | `float` | `1.0f` | How fast it plays at its own pitch (0.25 to 4.0) |
| `walls` | `float` | `0.0f` | How much what stands between muffles it; 1 is as in life |
| `air` | `float` | `1.0f` | How much the air_3d of the scene dulls it from afar; 1 is as in life |
| `paths` | `float` | `0.0f` | How much of it is heard round corners and through openings (0.0 to 1.0) |
| `echoes` | `float` | `1.0f` | How much of it the room echoes; 1 is as in life (0.0 to 4.0) |

### listener_3d

Where the player hears from; without one, the camera

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `volume` | `float` | `1.0f` | How loud this listener hears everything |
| `active` | `bool` | `true` | Whether this one is used |

### surface_kind

What a thing is made of, for how sound bounces off it and goes through it

| Value | What it does |
| --- | --- |
| `SURFACE_STONE` | Stone or concrete |
| `SURFACE_BRICK` | Brick |
| `SURFACE_WOOD` | Wood |
| `SURFACE_PLASTER` | Plaster |
| `SURFACE_GLASS` | Glass |
| `SURFACE_METAL` | Metal |
| `SURFACE_EARTH` | Earth |
| `SURFACE_WATER` | Water |
| `SURFACE_CLOTH` | Cloth |

### surface_3d

What an entity's shape is made of, for sound

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `kind` | `uint32_t` | `SURFACE_STONE` | What it is made of, for how it blocks and echoes sound |
| `density` | `float` | `0.0f` | Kilograms in a cubic meter; 0 is the usual for its kind |

### air_3d

The air of the scene, which takes the high notes from far sounds

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `temperature` | `float` | `20.0f` | Degrees Celsius |
| `humidity` | `float` | `50.0f` | Relative humidity in percent; dry air dulls more |
| `pressure` | `float` | `101.325f` | In kilopascals |
| `loss` | `float` | `1.0f` | How much of the loss is heard; 1 is as in life |

### ambience_shape

Where an ambience is heard

| Value | What it does |
| --- | --- |
| `AMBIENCE_BOX` | In a box |
| `AMBIENCE_BALL` | In a ball |
| `AMBIENCE_EVERYWHERE` | Everywhere |

### ambience_3d

The sound of a place, such as a forest or a cave. The layers are entities under it

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `shape` | `uint32_t` | `AMBIENCE_BOX` | Where it is heard, one of `ambience_shape` |
| `size` | `vector3` | `{ 10.0f , 4.0f , 10.0f }` | The box in meters; a ball is as wide as the first |
| `edge` | `float` | `3.0f` | Meters outside the shape it takes to fade out |
| `fade` | `float` | `2.0f` | Seconds a full change of level takes at least |
| `volume` | `float` | `1.0f` | How loud it is |
| `priority` | `int32_t` | `0` | Where places overlap, the higher is heard over the lower |
| `active` | `bool` | `true` | Whether it is on |

### ambience_kind

How a layer of an ambience plays

| Value | What it does |
| --- | --- |
| `AMBIENCE_BED` | All the time |
| `AMBIENCE_SHOT` | Now and then, from somewhere around the player |
| `AMBIENCE_FIELD` | All the time and from all around, as recorded with an ambisonic microphone |

### ambience_layer_3d

One sound of an `ambience_3d`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `clip` | `text` |  | A WAV or Ogg Vorbis file |
| `bus` | `text` |  | The mixer bus it plays through; empty is the master |
| `kind` | `uint32_t` | `AMBIENCE_BED` | A bed loops all the time; a shot plays now and then; a field is a bed recorded all around that stays put as the listener turns |
| `volume` | `float` | `1.0f` | How loud it is |
| `every_least` | `float` | `5.0f` | Seconds between shots at least |
| `every_most` | `float` | `20.0f` | Seconds between shots at most |
| `near` | `float` | `5.0f` | Meters away the nearest shot sounds |
| `far` | `float` | `20.0f` | Meters away the farthest shot sounds |
| `pitch_swing` | `float` | `0.1f` | How far a shot may stray from its pitch; 0.1 is a tenth |

### echoes_mode

How the echoes of a room are worked out

| Value | What it does |
| --- | --- |
| `ECHOES_BAKED` | Ahead of time, at each `echo_point_3d` |
| `ECHOES_LIVE` | While the game plays, from the walls around the listener |

### echoes_3d

Gives the scene echoes that follow from its walls

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `bus` | `text` |  | The mixer bus with a room effect that the echoes play on |
| `mode` | `uint32_t` | `ECHOES_BAKED` | Baked reads the echo points; live traces the level around the listener as it plays |
| `level` | `float` | `0.0f` | Decibels added to every echo |

### echo_point_3d

A place where the echoes are worked out ahead of time

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `low` | `float` | `0.05f` | Seconds the echo lasts below 500 Hz |
| `middle` | `float` | `0.05f` | Seconds it lasts from 500 Hz to 4 kHz |
| `high` | `float` | `0.05f` | Seconds it lasts above 4 kHz |
| `span` | `float` | `1.0f` | Meters a sound goes between walls, on average |
| `level` | `float` | `- 60.0f` | Decibels of echo against the sound itself |
| `baked` | `bool` | `false` | Set by the bake; off has not been traced yet |

### latency_facts

How late the player hears and presses, from `sounds.look`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `system` | `float` | `0.0f` | How late the system says its sound is, in seconds |
| `sound` | `float` | `0.0f` | What `sounds.latency_set` added for the sound |
| `input` | `float` | `0.0f` | What it added for the input |
| `testing` | `bool` | `false` | Whether a test runs |
| `click` | `int32_t` | `- 1` | The number of the click just heard |
| `since` | `float` | `0.0f` | Seconds since that click |
| `taps` | `int32_t` | `0` | How many taps count, up to the last 64 |
| `offset` | `float` | `0.0f` | How late the taps are, in seconds |
| `spread` | `float` | `0.0f` | How far they usually stray from that. Above about 0.03, ask the player to go on |

### sound_facts

The sound clock and the score that plays, from `sounds.look`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `frame` | `int64_t` | `0` | The frame of the sound clock that is mixed next |
| `sample_rate` | `int32_t` | `0` | Frames a second |
| `bar` | `int32_t` | `0` | The bar of the score |
| `beat` | `double` | `0.0` | The beat of the score |
| `tempo` | `float` | `0.0f` | Beats a minute |
| `part` | `char [ 32 ]` | `{ }` | The part of the score |
| `next_beat` | `int64_t` | `0` | The frame of the next beat |
| `next_bar` | `int64_t` | `0` | The frame of the next bar |
| `heard` | `int64_t` | `0` | The frame the player hears now |
| `beat_heard` | `double` | `0.0` | The beat the player hears now. Draw notes and lights from this one |
| `latency` | `latency_facts` |  | How late the player hears and presses |

| Method | What it does |
| --- | --- |
| `int64_t after ( double seconds )` | The frame this many seconds from now |
| `double beat_pressed ( double seconds_ago )` | The beat that was heard when a key went down so many seconds ago |

## sounds.h

### sounds

A parameter of any system: plays sounds and music and sets the mixer

| Method | What it does |
| --- | --- |
| `void play ( asset sound, float volume, float pitch )`<br>`void play ( const char* name, float volume, float pitch )` | Plays a sound by its name in the `sounds` folder, by its path or as an `asset` |
| `void play_on ( const char* bus, asset sound, float volume, float pitch, float speed )`<br>`void play_on ( const char* bus, const char* name, float volume, float pitch, float speed )` | Plays a sound on a bus. `speed`, from 0.25 to 4, plays it faster or slower at the same pitch |
| `void play_at ( const vector3d& place, const char* name, float volume, float pitch, const char* bus, float near, float far, float walls )` | Plays a sound once at a place in the world: in full within `near`, silent past `far`, and muffled by walls when `walls` is above 0 |
| `void play_when ( int64_t frame, const char* name, float volume, float pitch, const char* bus )` | Plays a sound on an exact frame of the sound clock |
| `void caption ( const char* key, const char* speaker, float seconds, bool spoken )` | Shows a caption without a captions file: a text of the string tables, who says it, and how long it stays; 0 is as long as it takes to read |
| `void say ( const char* words, float speed, float pitch, float volume, const char* bus )` | Reads English words aloud with the engine's own voice, for menus and chat. `speed` is from 0.4 to 4 and `pitch` from 0.35 to 4; a new line stops the one before, and empty words only stop it |
| `sound_facts look ( )` | The sound clock,and where the score that plays has come to |
| `bus_facts listen ( const char* bus )` | The level, loudness and bands of a bus |
| `void score ( const char* file, const char* part )` | Starts a score at a part, or at its first |
| `void score_end ( float seconds )` | Fades the score out |
| `void part ( const char* name, const char* start )` | Goes on to another part of the score as the score says, or at `now`, `beat`, `bar` or `end` |
| `void layer ( const char* name, float decibels, float seconds, const char* start )` | Sets the level of one of the score's layers |
| `void hit ( const char* name )` | Plays one of the score's hits over it |
| `void headphones ( bool on )` | Plays sounds with a place as two ears hear them |
| `void latency_test ( bool silent, float clicks_a_minute )` | Starts the clicks a player taps along with, to measure how late the sound comes |
| `void latency_tap ( float seconds_ago )` | Tells one tap of the player |
| `void latency_end ( )` | Ends the measuring |
| `void latency_set ( float sound, float input )` | Sets how late sound and input come, in seconds |
| `void value ( const char* name, float value )` | Sets a value that the mixer's drives follow |
| `void tune ( const char* block, const char* setting, float value, float seconds )` | Turns a setting of a sound block, or a knob of a tone by its file |
| `void choose ( const char* name, const char* value )` | Makes a choice for sound sets, such as the ground under the player |
| `void bus_gain ( const char* bus, float decibels, float seconds )` | Sets how loud a bus is, in decibels, gliding there over some seconds |
| `void bus_mute ( const char* bus, bool mute )` | Mutes a bus, or lets it be heard |
| `void effect ( const char* bus, const char* effect, const char* setting, float value, float seconds )` | Sets one setting of an effect on a bus |
| `void effect_enable ( const char* bus, const char* effect, bool enabled, float seconds )` | Fades an effect on a bus in or out |
| `void music ( const char* file, float seconds, const char* bus, float volume )` | Plays a file as music, crossfading from what was playing |
| `void mood ( const char* name, float seconds )` | Moves the mix into a mood, or back out of it without a name |
| `void music_end ( float seconds )` | Fades the music out |
| `bool microphone_open ( const char* device, float seconds )` | Opens a microphone by name, or the system's own, and keeps the last `seconds` of what it hears |
| `void microphone_close ( )` | Closes the microphone. What it recorded can still be read, played and saved |
| `microphone_facts microphone_look ( )` | Whether the microphone is open, and how loud it is |
| `int32_t microphone_read ( float* samples, int32_t room )` | Copies what was heard since the last read, mixed to one channel, and gives how many samples that was |
| `bool microphone_hear ( const char* bus, float volume )` | Plays the microphone on a bus as it is heard |
| `void microphone_quiet ( )` | Stops playing the microphone |
| `bool microphone_play ( const char* bus, float volume )` | Plays back what was recorded, once |
| `bool microphone_save ( const char* file )` | Writes what was recorded as a WAV file |
| `int32_t microphone_name ( int32_t index, char* text, int32_t room )` | Copies the name of one of the system's microphones, and gives how many there are |
| `bool osc_listen ( int32_t port, bool network )` | Starts listening for OSC messages, from this computer or from the network |
| `bool osc_read ( osc_message& into )` | Takes the oldest message that came in; no when there is none |
| `bool osc_send ( const char* to, const osc_message& one )` | Sends a message to an address and port, such as `192.168.1.20:8000` |
| `void osc_close ( )` | Stops listening and sending |

## storage.h

### saves

A parameter of a frame system: saves the whole game and goes back to it

| Method | What it does |
| --- | --- |
| `bool keep ( const char* slot, const char* title )` | Saves the game under a name |
| `bool open ( const char* slot )` | Goes back to a saved game |
| `bool drop ( const char* slot )` | Deletes a saved game |
| `bool restore ( const char* slot )` | Brings back the save that the last one replaced |
| `int32_t count ( )` | How many saved games there are |
| `save_facts look ( int32_t number )` | What is known of a saved game, by its number from 0 |
| `bool has ( const char* slot )` | Whether there is a save under this name |

### photos

A parameter of a frame system: takes pictures of the game and keeps them as PNG files

| Method | What it does |
| --- | --- |
| `bool take ( const char* name, int32_t width, int32_t height )` | Takes a photo of the next frame under a name, or a number without one, as large as the window or as given |
| `photo_facts look ( )` | What is known of the photos of this session |

### choices

A parameter of a frame system: what this player chose, such as volume or mouse speed, kept between sessions and apart from saved games

| Method | What it does |
| --- | --- |
| `float number ( const char* name, float fallback )` | The number kept under a name, or the fallback when there is none |
| `int32_t whole ( const char* name, int32_t fallback )` | The number kept under a name as a whole number, or the fallback when there is none |
| `bool on ( const char* name, bool fallback )` | Whether the switch kept under a name is on, or the fallback when there is none |
| `const char* words ( const char* name, const char* fallback )` | The text kept under a name, or the fallback when there is none |
| `bool has ( const char* name )` | Whether anything is kept under this name |
| `bool set_number ( const char* name, float value )` | Keeps a number under a name |
| `bool set_whole ( const char* name, int32_t value )` | Keeps a whole number under a name |
| `bool turn ( const char* name, bool value )` | Keeps a switch under a name, on or off |
| `bool set_words ( const char* name, const char* value )` | Keeps a text under a name |
| `bool drop ( const char* name )` | Forgets what is kept under a name |

## talks.h

### talk

Leads through the lines of a conversation

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `line` | `int32_t` | `- 1` | The number of the line that is said, or -1 |
| `word` | `uint32_t` | `0` | The word the line sends on the next tick |
| `time` | `float` | `0.0f` | Seconds since the line began |
| `other` | `entity` |  | Who it talks to; the talk ends when that entity is gone |

| Method | What it does |
| --- | --- |
| `bool going ( )` | Whether a conversation goes on |
| `void end ( )` | Ends it |
| `auto row ( const list& lines )` | The row of the line that is said, or none |
| `bool go ( const list& lines, const char* key, facts& known )` | Goes to a line, or to the one it names in `otherwise` when what it needs is not true |
| `bool begin ( const list& lines, const char* key, facts& known, entity with )` | Begins a conversation at a line |
| `const char* answer_of ( const row_of& from, int32_t which )` | The words of an answer of a row, from 0 to 3 |
| `const char* goes_of ( const row_of& from, int32_t which )` | Where an answer of a row leads |
| `const char* asks_of ( const row_of& from, int32_t which )` | What has to be true for an answer of a row |
| `bool offers ( const list& lines, int32_t answer, const facts& known )` | Whether an answer can be given now |
| `bool asks ( const list& lines, const facts& known )` | Whether the line waits for an answer |
| `bool next ( const list& lines, facts& known )` | Goes to the line after this one; false when it waits for an answer or was the last |
| `bool answer ( const list& lines, int32_t which, facts& known )` | Gives an answer; false when it is not offered |
| `int32_t letters ( const char* says, float speed )` | How many bytes of the words to show by now, for words that appear letter by letter |

## testing.h

### widget

What a test found on the screen: true when there is such a widget

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `count` | `int32_t` | `0` | How many widgets the name matches; the rest is about the first |
| `kind` | `ui_kind` | `ui_kind :: END` | What kind of widget it is |
| `path` | `const char*` | `""` | Its keys from the outside in, such as `options/Resume` |
| `words` | `const char*` | `""` | The words it shows |
| `value` | `const char*` | `""` | What it holds, as text |
| `amount` | `float` | `0.0f` | How far a slider or a bar is, from 0 to 1 |
| `on` | `bool` | `false` | Whether a check is ticked |
| `enabled` | `bool` | `false` | Whether it can be used |
| `focused` | `bool` | `false` | Whether it has the focus |
| `x` | `float` | `0.0f` | Its left edge in pixels |
| `y` | `float` | `0.0f` | Its top edge in pixels |
| `width` | `float` | `0.0f` | How wide it is |
| `height` | `float` | `0.0f` | How high it is |

| Method | What it does |
| --- | --- |
| `bool says ( const char* wanted )` | Whether these are its words |
| `bool holds ( const char* wanted )` | Whether this is its value: a field's text, `on` or `off` for a check, such as `75 percent` for a slider |

### trial_line

What the connection of the players in a test is like

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `delay` | `double` | `0.0` | Milliseconds a packet takes each way |
| `jitter` | `double` | `0.0` | How many milliseconds that varies |
| `loss` | `double` | `0.0` | The share of packets that get lost, from 0 to 1 |
| `seed` | `uint64_t` | `1` | Picks which packets are lost and late |

### picture_area

A rectangle of a picture, in pixels

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `x` | `float` | `0.0f` | Its left edge |
| `y` | `float` | `0.0f` | Its top edge |
| `width` | `float` | `0.0f` | How wide it is |
| `height` | `float` | `0.0f` | How high it is |

### picture_rules

How alike a test's picture and the kept one have to be

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `far` | `float` | `0.04f` | How far apart two pixels may look, where black and white are 1 apart |
| `share` | `float` | `0.001f` | The share of pixels that may be further apart than that |
| `leave` | `picture_area [ 8 ]` |  | Up to 8 rectangles that are not compared |

### trial

A test's world and what a test can do with it: let time pass, give input, change things and check them

| Method | What it does |
| --- | --- |
| `bool step ( int64_t ticks )` | Runs this many ticks; false once the test has used up its time |
| `int64_t tick ( )` | How many ticks the test has run |
| `int64_t ticks_in ( double seconds )` | How many ticks a time takes, rounded up |
| `bool pass ( double seconds )` | Runs for this many seconds of game time |
| `bool until ( double seconds, const condition& held )` | Runs until the function answers true, for at most this many seconds; false when it never did |
| `bool hold ( const report_spot& action, double seconds, float x, float y, int32_t player )` | Holds an action of the action file for this many seconds, while the test lets time pass |
| `bool press ( const report_spot& action, int32_t player )` | Presses an action for one tick |
| `bool check ( bool held, const report_spot& words, const kinds&  )` | Says whether something holds, and fails the test with its file and line when it does not. `{}` in the words is filled with the values that follow |
| `commands change ( )` | Commands, as a system gets them; they are carried out before the next tick, query or look |
| `entity create ( )` | Makes an entity with these components at once |
| `entity place ( const char* pattern, const places&  )` | Places a pattern at once |
| `report say ( )` | Writes to the log, as a system does |
| `query < parts > all ( )` | Every entity with these components, for a `for` loop; `type&` may be written to, `const type` only read |
| `events < type > heard ( )` | The events of one type sent in the last tick |
| `type& resource ( )` | A resource of the game, to read or change |
| `entity named ( const char* name )` | The entity with this name, or none |
| `const type* look ( entity which )` | Reads a component of an entity; null when it has none |
| `int32_t faults ( )` | How many faults the game has logged. Asking says they were expected, so they no longer fail the test |
| `void screen ( float width, float height )` | Sets the size of the screen the interface is laid out for; it starts as the project's window |
| `widget find ( const char* name, ui_kind kind )` | Looks for a widget of the game's interface by its path, the end of it, or the words it shows, and says how it is |
| `bool click ( const report_spot& name, ui_kind kind )` | Clicks a widget as a player would, scrolling to it first; fails the test when it is missing, turned off or covered |
| `bool slide ( const report_spot& name, float share )` | Moves a slider, from 0 at its start to 1 at its end |
| `bool write ( const report_spot& name, const char* words )` | Replaces what a text field holds and presses Enter |
| `bool drag ( const report_spot& name, const char* onto )`<br>`bool drag ( const report_spot& name, float across, float down )` | Holds a widget, moves it onto another one or by a distance in pixels, and lets go |
| `bool steer ( float across, float down, const report_spot& from )` | Moves the focus to the next widget that way, as a pad does |
| `bool confirm ( const report_spot& from )` | Presses the widget that has the focus |
| `bool back ( const report_spot& from )` | Goes back, as a pad's back button does |
| `bool picture ( const report_spot& title, const picture_rules& rules )` | Draws the game and compares it with the picture kept under this name; fails the test when they look different |
| `bool serve ( int32_t players, const trial_line& line, const report_spot& from )` | Starts the game anew as a server with this many players, before the test's first tick; the test is then the server's side |
| `trial player ( int32_t which )` | The side of one player, counted from 0, with everything a test can do |
| `void leave ( )` | Ends this player's connection, as quitting does |

## ui.h

### ui_vision

The kinds of color vision `ui.color_vision` helps with

| Value | What it does |
| --- | --- |
| `FULL` | Full color vision, no filter |
| `RED_WEAK` | Red is weak or missing (protanopia) |
| `GREEN_WEAK` | Green is weak or missing (deuteranopia), the most common kind |
| `BLUE_WEAK` | Blue is weak or missing (tritanopia) |

### ui_anchor

Where `ui.anchor` pins an item in its parent

| Value | What it does |
| --- | --- |
| `TOP_LEFT` | The top left corner |
| `TOP` | The middle of the top edge |
| `TOP_RIGHT` | The top right corner |
| `LEFT` | The middle of the left edge |
| `CENTER` | The center |
| `RIGHT` | The middle of the right edge |
| `BOTTOM_LEFT` | The bottom left corner |
| `BOTTOM` | The middle of the bottom edge |
| `BOTTOM_RIGHT` | The bottom right corner |

### ui_captions

Which captions the player wants, for `ui.captions`

| Value | What it does |
| --- | --- |
| `OFF` | None |
| `SPEECH` | Only what is spoken, the choice a game starts with |
| `ALL` | Speech and other sounds, such as a door |

### ui_align

How a container lines up its children across its direction

| Value | What it does |
| --- | --- |
| `START` | At the left or top |
| `CENTER` | In the middle |
| `END` | At the right or bottom |
| `STRETCH` | Stretched to fill it |

### ui_argument

A number or words to put into a text of `ui.say`. Plain numbers and strings turn into one by themselves

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `number` | `double` | `0.0` | The number |
| `words` | `const char*` | `nullptr` | The words, when it is not a number |
| `whole` | `bool` | `false` | Whether the number has no fraction |

### ui_device

What the player used last

| Value | What it does |
| --- | --- |
| `KEYS` | Keyboard and mouse |
| `PAD` | A gamepad |
| `TOUCH` | The screen |

### ui_spot

Where something is on the screen

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `at` | `vector2` |  | From 0, 0 at the top left to 1, 1 at the bottom right; outside of it when it is out of view |
| `distance` | `float` | `0.0f` | Meters from the camera; 0 in 2D |
| `seen` | `bool` | `false` | Whether it is in view |

### interface_panel

Puts the `interface_page` of its entity on a flat or curved surface in the 3D world

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `size` | `vector2` | `{ 1.6f , 0.9f }` | How wide and high it is in the world, in meters |
| `across` | `uint32_t` | `960` | How many pixels wide the page is; more make its text smaller and sharper (8.0 to 4096.0) |
| `down` | `uint32_t` | `540` | How many pixels high the page is (8.0 to 4096.0) |
| `curve` | `float` | `0.0f` | How far it bends around whoever stands before it, in degrees; less than 0 bends it away (-350.0 to 350.0) |
| `reach` | `float` | `4.0f` | How far from the camera it can be clicked, in meters |
| `clicks` | `bool` | `true` | The mouse or the middle of the view can press its buttons |
| `lit` | `bool` | `false` | Lamps light it like paper; off glows like a screen |

### interface_page

Shows a page of the interface while the game runs, without code

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `file` | `text` |  | The page in the game's folder, such as hud.page |
| `about` | `entity` |  | Whose values it shows; its own entity when empty |
| `order` | `int32_t` | `0` | Pages with a higher number lie above the others |
| `on` | `bool` | `true` | On shows it |

## vectors.h

### vector2

Two numbers: a place, a direction or a size in 2D

| Method | What it does |
| --- | --- |
| `float dot ( vector2 other )` | The dot product |
| `float cross ( vector2 other )` | The cross product, which is one number in 2D |
| `float length_squared ( )` | The square of the length, faster to compare |
| `float length ( )` | The length |
| `float distance ( vector2 other )` | How far it is to another |
| `float distance_squared ( vector2 other )` | The square of that distance, faster to compare |
| `vector2 normalized ( )` | The same direction with length 1; zero stays zero |
| `vector2 limited ( float most )` | The same direction, no longer than `most` |
| `vector2 lerp ( vector2 to, float amount )` | A blend with another, from 0 to 1 |
| `vector2 toward ( vector2 to, float step )` | Moves toward another by at most `step` |
| `vector2 reflect ( vector2 normal )` | Bounces off a surface with this normal |
| `vector2 project ( vector2 onto )` | The part of it along another |
| `vector2 perpendicular ( )` | Turned to the left by a quarter |
| `vector2 smallest ( vector2 other )` | The smaller of each part |
| `vector2 largest ( vector2 other )` | The larger of each part |
| `bool near ( vector2 other, float within )` | Whether another is at most `within` away |
| `float angle ( )`<br>`float angle ( vector2 other )` | Its own direction in radians, or the angle to another with its sign |
| `vector2 rotated ( float turn )` | Turned to the left by an angle in radians |

### vector3

Three numbers: a place, a direction or a size in 3D

| Method | What it does |
| --- | --- |
| `float dot ( vector3 other )` | The dot product |
| `vector3 cross ( vector3 other )` | The cross product |
| `float length_squared ( )` | The square of the length, faster to compare |
| `float length ( )` | The length |
| `float distance ( vector3 other )` | How far it is to another |
| `float distance_squared ( vector3 other )` | The square of that distance, faster to compare |
| `float length_2d ( )` | The length on the ground, without the height y |
| `float distance_2d ( vector3 other )` | How far it is on the ground, without the height y |
| `vector3 normalized ( )` | The same direction with length 1; zero stays zero |
| `vector3 limited ( float most )` | The same direction, no longer than `most` |
| `vector3 lerp ( vector3 to, float amount )` | A blend with another, from 0 to 1 |
| `vector3 toward ( vector3 to, float step )` | Moves toward another by at most `step` |
| `vector3 reflect ( vector3 normal )` | Bounces off a surface with this normal |
| `vector3 project ( vector3 onto )` | The part of it along another |
| `vector3 smallest ( vector3 other )` | The smaller of each part |
| `vector3 largest ( vector3 other )` | The larger of each part |
| `bool near ( vector3 other, float within )` | Whether another is at most `within` away |
| `float angle ( vector3 other )` | The angle to another, in radians |

### vector4

Four numbers, such as a color

| Method | What it does |
| --- | --- |
| `float dot ( vector4 other )` | The dot product |
| `float length_squared ( )` | The square of the length, faster to compare |
| `float length ( )` | The length |
| `float distance ( vector4 other )` | How far it is to another |
| `float distance_squared ( vector4 other )` | The square of that distance, faster to compare |
| `vector4 normalized ( )` | The same direction with length 1; zero stays zero |
| `vector4 limited ( float most )` | The same direction, no longer than `most` |
| `vector4 lerp ( vector4 to, float amount )` | A blend with another, from 0 to 1 |
| `vector4 toward ( vector4 to, float step )` | Moves toward another by at most `step` |
| `vector4 smallest ( vector4 other )` | The smaller of each part |
| `vector4 largest ( vector4 other )` | The larger of each part |
| `bool near ( vector4 other, float within )` | Whether another is at most `within` away |

### vector2d

A `vector2` in double precision, for places in the world

| Method | What it does |
| --- | --- |
| `double dot ( vector2d other )` | The dot product |
| `double cross ( vector2d other )` | The cross product, which is one number in 2D |
| `double length_squared ( )` | The square of the length, faster to compare |
| `double length ( )` | The length |
| `double distance ( vector2d other )` | How far it is to another |
| `double distance_squared ( vector2d other )` | The square of that distance, faster to compare |
| `vector2d normalized ( )` | The same direction with length 1; zero stays zero |
| `vector2d limited ( double most )` | The same direction, no longer than `most` |
| `vector2d lerp ( vector2d to, double amount )` | A blend with another, from 0 to 1 |
| `vector2d toward ( vector2d to, double step )` | Moves toward another by at most `step` |
| `vector2d reflect ( vector2d normal )` | Bounces off a surface with this normal |
| `vector2d project ( vector2d onto )` | The part of it along another |
| `vector2d perpendicular ( )` | Turned to the left by a quarter |
| `vector2d smallest ( vector2d other )` | The smaller of each part |
| `vector2d largest ( vector2d other )` | The larger of each part |
| `bool near ( vector2d other, double within )` | Whether another is at most `within` away |
| `vector2 single ( )` | The same in single precision |

### vector3d

A `vector3` in double precision, for places in the world

| Method | What it does |
| --- | --- |
| `double dot ( vector3d other )` | The dot product |
| `vector3d cross ( vector3d other )` | The cross product |
| `double length_squared ( )` | The square of the length, faster to compare |
| `double length ( )` | The length |
| `double distance ( vector3d other )` | How far it is to another |
| `double distance_squared ( vector3d other )` | The square of that distance, faster to compare |
| `double length_2d ( )` | The length on the ground, without the height y |
| `double distance_2d ( vector3d other )` | How far it is on the ground, without the height y |
| `vector3d normalized ( )` | The same direction with length 1; zero stays zero |
| `vector3d limited ( double most )` | The same direction, no longer than `most` |
| `vector3d lerp ( vector3d to, double amount )` | A blend with another, from 0 to 1 |
| `vector3d toward ( vector3d to, double step )` | Moves toward another by at most `step` |
| `vector3d reflect ( vector3d normal )` | Bounces off a surface with this normal |
| `vector3d project ( vector3d onto )` | The part of it along another |
| `vector3d smallest ( vector3d other )` | The smaller of each part |
| `vector3d largest ( vector3d other )` | The larger of each part |
| `bool near ( vector3d other, double within )` | Whether another is at most `within` away |
| `vector3 single ( )` | The same in single precision |

### quaternion

A turn in 3D. `turn * vector` turns a vector, and `second * first` does one turn after another

| Method | What it does |
| --- | --- |
| `vector3 rotate ( vector3 of )` | Turns a vector, the same as `turn * vector` |
| `float dot ( quaternion other )` | The dot product, near 1 or -1 when both turn alike |
| `float length ( )` | Its length, which is 1 for a turn |
| `quaternion normalized ( )` | The same turn with length 1 again, after many were combined |
| `quaternion conjugate ( )` | The opposite turn, for a length of 1 |
| `quaternion inverse ( )` | The opposite turn, whatever the length |
| `vector3 right ( )` | Where +x points once turned |
| `vector3 up ( )` | Where +y points once turned |
| `vector3 forward ( )` | Where -z points once turned |
| `float angle ( quaternion other )` | The angle to another turn, in radians |
| `quaternion slerp ( quaternion to, float amount )` | A turn part of the way to another, from 0 to 1, at an even pace |
| `quaternion toward ( quaternion to, float step )` | Turns toward another by at most `step` radians |

## water.h

### water_wave

One of the waves a `water_3d` is made of

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `across` | `float` | `0.0f` | How often it fits into the tile along X |
| `along` | `float` | `0.0f` | How often it fits into the tile along Z |
| `rises` | `float` | `0.0f` | How far it lifts the surface, in meters |
| `turns` | `float` | `0.0f` | How often it passes while the tile of time lasts |

### water_waves

All waves of a `water_3d`, worked out once by `water_make`

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `rows` | `water_wave [ LATHE_WATER_WAVES ]` |  | The waves, longest first |
| `sharp` | `float` | `0.0f` | How far they draw the surface together at their tops |

### water_spot

What the waves do to one place

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `moved` | `vector3` |  | How far the surface is moved from where it rests, in meters |
| `facing` | `vector3` | `{ 0.0f , 1.0f , 0.0f }` | Which way the surface faces |

### water_wrap

```cpp
double water_wrap ( double turns )
```

What is left of a number of turns without the whole ones

### water_sine

```cpp
float water_sine ( double turns )
```

The sine of a number of turns, the same bits on every computer

### water_chance

```cpp
float water_chance ( uint32_t seed, uint32_t step )
```

A number from 0 to 1 that depends on the seed and the step

### water_whole

```cpp
float water_whole ( float value )
```

The nearest whole number

### water_make

```cpp
water_waves water_make ( const water_3d& from )
```

Works out the waves of a `water_3d`

### water_shift

```cpp
water_spot water_shift ( const water_waves& of, double x, double z, double seconds )
```

Where the waves take the point of the surface that rests at a place

### water_at

```cpp
water_spot water_at ( const water_waves& of, double x, double z, double seconds )
```

What the surface is like straight above a place

### water_height

```cpp
float water_height ( const water_3d& of, double x, double z, double seconds )
```

How far the surface is above or below its rest at a place and a time, in meters

## ways.h

### ways

A parameter of any system: asks about the ground of navigation meshes. `who` is an entity with a `nav_agent_3d` whose size, mesh and costs count; without one, a mesh for a person is used

| Method | What it does |
| --- | --- |
| `bool nearest ( vector3 point, vector3& out, entity who )` | The nearest place on the ground |
| `float length ( vector3 from, vector3 to, entity who )` | How long the way between two places is, in meters; below 0 when there is none |
| `int32_t find ( vector3 from, vector3 to, vector3* corners, int32_t most, entity who )` | The corners of the way between two places, both ends included; gives how many it wrote |
| `bool clear ( vector3 from, vector3 to, vector3& stopped, entity who )` | Whether one can walk straight from one place to another; `stopped` is where it ends |
| `void many ( const way_ask* list, int32_t count, way_found* out )` | Answers a list of questions at once on several threads, faster than one by one |

## world.h

### query

A system's view of the entities that have its parts. `const type&` reads and `type&` writes; walk it with `for ( auto [ a, b ] : things )`

| Method | What it does |
| --- | --- |
| `match find ( entity which )` | The row of one entity. It says no when the entity is gone or lacks one of the parts |

### contents

The items of a `buffer`, as an array

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `values` | `const type*` | `nullptr` | The first item |
| `count` | `int32_t` | `0` | How many there are |

### commands

A parameter of any system: changes to the world, done in a fixed order when the phase ends

| Method | What it does |
| --- | --- |
| `entity create ( )` | Makes an entity with these components |
| `entity place ( const char* pattern )`<br>`entity place ( const char* pattern, vector3d where )`<br>`entity place ( const char* pattern, vector3d where, quaternion turned )`<br>`entity place ( const char* pattern, vector2d where, float angle )` | Places a pattern into the world |
| `bool open_scene ( const char* scene )` | Goes to another scene |
| `bool add_scene ( const char* scene, int32_t a_tick )` | Opens a scene beside the open one, so many entities per tick |
| `bool drop_scene ( const char* scene )` | Removes a scene opened beside the first |
| `scene_state look_scene ( const char* scene )` | Whether a scene beside the first is shut, coming or open |
| `void destroy ( entity which )` | Removes an entity and everything below it |
| `void add ( entity which, const type& value )` | Adds a component to an entity |
| `void remove ( entity which )` | Takes a component away from an entity |
| `void set ( entity which, const type& value )` | Gives a component new values |
| `void attach ( entity child, entity parent, bool stay )` | Puts an entity under another, so it moves along |
| `void detach ( entity child, bool stay )` | Takes an entity out from under its parent |
| `void tag ( entity which, const char* name )` | Gives an entity a tag of the project, by name |
| `void untag ( entity which, const char* name )` | Takes a tag away |
| `void turn_off ( entity which )` | Turns an entity and everything below it off |
| `void turn_on ( entity which )` | Turns it on again |
| `void fill ( entity which, const type& of, const buffer < part >& list, const part* values, int32_t count )` | Replaces the items of a component's list |
| `contents < part > read ( const buffer < part >& list )` | The items of a component's list |

### events

A parameter of any system: the events of one type sent in the last phase, for a `for` loop

### gained_event

One entity that gained a component

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The entity |

### lost_event

One entity that lost a component

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `who` | `entity` |  | The entity, which may be gone |
| `was` | `type` |  | The values the component had |

### gained

A parameter of any system: the entities that gained a component or tag since the system last ran

### lost

A parameter of any system: the entities that lost a component or tag since the system last ran

### rows

A parameter of any system: the rows of a data table, read from a file of the game

| Method | What it does |
| --- | --- |
| `int32_t count ( )` | How many rows it has |
| `const type* find ( const char* key )`<br>`const type* find ( asset file )` | The row with this key, or the object in this file; none when it is not there |
| `const char* key ( const type* one )` | The key of a row |

### table_row

A row of some table; no when there is none

| Field | Type | Default | What it does |
| --- | --- | --- | --- |
| `table` | `const char*` | `""` | The name of the struct its table is read into |

| Method | What it does |
| --- | --- |
| `const char* key ( )` | Its key |
| `const type* as ( )` | The row itself when it is of this type, else none |
| `bool has ( const char* field )` | Whether it has a field with this name |
| `double number ( const char* field, double fallback )` | The number in a field, or `fallback`; `offset.y` and `shots.0` reach inside |
| `const char* words ( const char* field, const char* fallback )` | The words in a field, or the name of a choice |
| `asset file ( const char* field )` | The file in a field |

### tables

A parameter of any system: finds a row in any data table by its key, for code that does not know which table it is in

| Method | What it does |
| --- | --- |
| `table_row find ( uint32_t key )`<br>`table_row find ( const char* key )` | The row with this key, or with the number a bag or a quest keeps of it; the first table of the game that has it |

### emit

A parameter of any system: sends an event, `tell ( { ... } )`, which other systems read in the next phase

| Method | What it does |
| --- | --- |
| `void after ( double seconds, const type& value, entity who )` | Sends an event once so many seconds of game time have passed; given an entity, only if that entity is still there |
| `void forget ( entity who )` | Drops the events of this type that are still waiting: those of one entity, or all of them |

### resource

```cpp
type& resource ( context& at, bool write )
```

A resource of the world, for code that has the context and no parameter of its own
