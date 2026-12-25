# 2D animation

Skeletal animation for 2D characters (`src/animation`): bones, sprites bent by them, bones that reach for targets, clips of keys played by an animator with fades and events, rigs made from layered art, the Animation view where clips are keyed, recorded and shaped, and the editor actions and brush that make, bind and weigh rigs.

## Bones

A bone is an entity with a `bone_2d`. Its place, turn and size are the entity's own `position`, `rotation_2d` and `scale`, so a bone moves like any entity and carries its children with it. A bone's parent bone is the nearest entity above it in the hierarchy that is a bone; entities between them, such as a group, are passed through.

| Field | Default | Meaning |
| --- | --- | --- |
| `length` | 1 | how long it is in units, along its own x; its tip is its length along x from its place |
| `rest_position` | 0, 0 | its place in its parent when at rest |
| `rest_angle` | 0 | its turn in its parent at rest, in radians |
| `rest_scale` | 1, 1 | its size at rest |

The rest pose is the pose a character is built in. `bones_rest` puts a bone and every bone under it back in it.

A bone's place in the world is its transform combined with its parents', as for every entity ([play.md](play.md#shapes-and-cameras)). All of it is 32-bit floats for turns and sizes and 64-bit numbers for places, with Lathe's own sine, cosine and arc tangent and no fused multiply-add, so the same pose gives the same bits on Windows and Linux, in debug and release builds.

## Skins

A `skin_2d` beside a `sprite_2d` bends the sprite with bones. The sprite's picture becomes a grid of points, `columns` by `rows` cells, each cell two triangles; every point leans on up to four bones with weights that add up to one.

| Field | Default | Meaning |
| --- | --- | --- |
| `bones` | none | up to 8 links to the bones it follows |
| `weights` | empty | each point's bones and weights, below |
| `binds` | empty | where each bone stood when the skin was bound, below |
| `columns`, `rows` | 1, 1 | the grid, 1 to 64 cells each way |

`weights` is kept in the scene as one buffer, 12 bytes for each point, row by row from the bottom left: four bytes naming the bone slots it leans on (255 for none), then four 16-bit weights. A point's weights add up to exactly 65,535, or are all zero, and then it leans on the first bone that is there. With no weights at all every point follows the first bone, which is how a sprite is bound whole to one bone.

`binds` holds, for each of the eight slots, six 32-bit floats: the 2 by 2 matrix and the move that take a point of the sprite, as placed when it was bound, into the bone as it stood then. While drawing, each point is taken through each of its bones' binds and then by where the bone is now, and the results are blended by the weights:

```
point in the world = sum over its bones of weight * ( bone now * bind ) * point in the sprite
```

A skinned sprite's own place is set aside, as with glTF skins: its bones alone put it in the world. A bone that has been destroyed is passed over and the other weights of the point share its part.

A skin is checked before it is drawn. A grid outside 1 to 64, weights of the wrong size, a weight on a slot past the eighth, weights that do not add up, binds of the wrong size or binds that are not numbers make the skin refuse with the reason, for example `the weights of point 0 add up to 100, not 65535`, and the sprite is drawn flat in its place instead.

The engine's drawing system draws a skinned sprite as its triangles, through the same canvas as other sprites: each triangle carries its part of the picture (or of the sheet cell `frame` shows), with the sprite's color, `flip_x`, `flip_y` and `smooth`, sorted by the sprite's depth among the other shapes, sprites and tile maps and lit by 2D lights like them. On the graphics card the triangles go in one vertex buffer per frame, drawn in runs that share a picture, with square texels for crisp sprites and blended ones for smooth sprites.

## In the editor

The scene view draws a bone as a narrow kite from its place to its tip with a dot at its joint, and a skinned sprite as its bent mesh with an outline. A click on a bone's body or inside a skinned mesh picks it. Dragging a picked bone by its body turns it to point at the pointer, one "Turn entity" step (Ctrl snaps to 15 degrees); dragging it near its joint moves it.

| Action | Does |
| --- | --- |
| `bone_create [parent=@id] [x=0] [y=0] [angle=0] [length=1] [name=Bone]` | Makes a bone at `x`, `y` in its parent, turned by `angle` radians, whose rest pose is where it starts. It is selected. One step. Entity and Bone in the menu |
| `skin_bind id=@sprite bones="@a @b" [columns=1] [rows=1] [falloff=4]` | Binds a sprite to 1 to 8 bones at the pose they are in, cuts it into the grid and gives each point weights by its distance to each bone (below). One step |
| `skin_weights_auto id=@sprite [columns] [rows] [falloff=4]` | Binds the skin again at the pose its bones are in and weighs every point again, on a new grid when one is given. One step |
| `bones_rest id=@entity` | Puts the bone, and every bone under it, back at rest. One step |

Automatic weights come from distance: a point leans on each bone by one over its distance to the bone, from its place to its tip, to the power of `falloff`, and the four strongest are kept and scaled to add up to one. A higher `falloff` makes joints sharper. The weights are rounded to whole 16-bit parts so that they add up to exactly 65,535, the parts left over going to the bones that lost the most in rounding.

## Reaching for targets

An `ik_2d` on a bone makes its tip reach for a target entity, turning it and the bones above it. It is solved on every fixed tick, after the bones are posed, and in the editor on every frame while the game is stopped, so a rig follows its targets while it is built.

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | none | the entity whose place the tip reaches for |
| `kind` | `two_bone` | `two_bone` bends the bone and its parent bone like an arm or a leg; `ccd` turns a chain of bones one at a time |
| `chain` | 2 | for `ccd`, how many bones from this one up the chain take part, 1 to 16 |
| `iterations` | 10 | for `ccd`, how many rounds over the chain at most, up to 64 |
| `weight` | 1 | how much of the solution is used, 0 to 1: one half turns each bone half way from where it was |
| `order` | 0 | goals with lower orders are solved first; equal orders go by stable id |
| `flip` | off | which side a two-bone limb bends to |

The two-bone solver measures the two segments, from the upper bone's place to the lower bone's place and from there to the tip, and finds the triangle they make with the target by the law of cosines: the upper bone turns so the joint lies to the left of the line to the target (to the right with `flip`), and the lower bone turns its tip onto the target. A target out of reach straightens the limb toward it. A bone with no parent bone turns to point at its target.

The CCD solver goes from the reaching bone up the chain, turning each bone so that the line from it to the tip points at the target, and repeats until the tip is within a ten-thousandth of a unit of the target or the rounds run out. Turns are kept within a half turn either way, so bones never wind up over many ticks.

Goals are gathered every tick and sorted by `order` and stable id, so the result is the same every run, on every system. Each solution is blended in by `weight` along the shorter way round.

| Action | Does |
| --- | --- |
| `ik_create id=@bone [kind=two_bone\|ccd] [chain=2] [target=@id]` | Adds an `ik_2d` to the bone. Without a target it makes an entity named after the bone with ` target` at the bone's tip, under the entity holding the chain so it does not move with it, and selects it. Component and Add IK in the menu. One step |

The scene view draws a thin line from a reaching bone's tip to its target, with a ring at the target.

## Clips

A clip is an entity with a `clip_2d`: keys for the bones and sprites of one character, kept in the scene like any other component, so clips save, undo, play, rewind and replay with everything else.

| Field | Default | Meaning |
| --- | --- | --- |
| `tracks` | empty | the clip's tracks and keys, below |
| `names` | empty | text with one name a line: the paths of the entities the tracks move, the pictures picture keys show and the names of events |
| `length` | 1 | seconds, more than 0 and at most 3600 |
| `rate` | 30 | frames a second, 1 to 240; keys made in the editor snap to frames |
| `loop` | on | whether time wraps at the end or holds there |

A track moves one channel of one entity. Its target is a line of `names`: a path of entity names from the animated entity down, separated by `/`, such as `Skeleton/Torso/Arm L`, each step the first child with that name; or the animated entity itself. Because tracks find their entities by name, a clip plays on any character whose parts are named the same, copies and patterns included.

| Channel | Moves | Keys |
| --- | --- | --- |
| `x`, `y` | `position` (or `position_2d`) | blend |
| `angle` | `rotation_2d`, in radians | blend |
| `scale_x`, `scale_y` | `scale` (or `scale_2d`) | blend |
| `picture` | the `sprite_2d`'s picture, so a slot can show another part of the art, as an attachment does in Spine; the value is a line of `names`, -1 for none | always step |
| `alpha` | the `sprite_2d`'s color alpha | blend |
| `frame` | the `sprite_2d`'s sheet cell | always step |
| `event` | nothing: it sends an event (below); the value is the event name's line | always step |
| a number of a component, such as `light_3d.intensity` | that number, in 2D and 3D ([below](#keying-any-number)) | blend; on and off, and named choices, always step |

`tracks` is one buffer, little-endian: a 32-bit count of tracks, then for each track its target (the line, or 4294967295 for the animated entity), its channel (0 x, 1 y, 2 angle, 3 scale_x, 4 scale_y, 5 picture, 6 alpha, 7 frame, 8 event, or 65536 plus the line of `names` that holds a number's name) and its count of keys, then that many keys of 28 bytes: the time in seconds and the value as 32-bit floats, the curve (0 linear, 1 step, 2 bezier) and four floats for the bezier handles.

A key's curve says how the value goes on to the next key. Linear goes in a straight line; step holds until the next key; bezier follows a cubic curve from the key to the next one with two handles, each written as how far along the way to the next key (0 to 1) and how far along the change of value, as CSS's cubic-bezier is. The curve is solved by halving the span 24 times, so every system gets the same bits. Before its first key a track holds the first value, after its last the last.

A clip is checked whenever it is read. A count past 1,024 tracks or 65,536 keys, a track or key cut off, a target or name past the end of `names`, an unknown channel or curve, a key not later than the one before it, a value or handle that is not a number, a bezier handle outside its span, bytes after the last key, or a length or rate out of range make it refuse with the reason, such as `track 0 claims 40 keys but the bytes end after 2 of them`, and an animator playing it does nothing.

### Keying any number

![A gate in the Scene view with its Open clip in the Animation view: rows for the door's turn and for the lamp's color and intensity, the intensity's curve below them, and key buttons beside the light's fields in the inspector](../media/properties.png)

A clip can move any number of any component on the entities under its animator (`src/animation/fields`), a game's own components included: a door's turn, a lamp's brightness and color, a camera's angle, a sound's volume. The channel is the component and the field, then the part when the field has several:

| Channel | Moves |
| --- | --- |
| `light_3d.intensity` | one number |
| `light_3d.color.x` | one part of a color or vector: `x`, `y`, `z` or `w` |
| `ik_3d.weights.2` | one number of a list, counted from 0 |
| `rotation.value.yaw` | a turn in radians about one axis: `yaw`, `pitch` or `roll` |
| `light_3d.shadows`, `light_3d.kind` | an on and off or a named choice, which change at a key and not between two |
| `morph_3d.Smile` | a [morph target](#morph-targets) of the model, by its name |

The three angles of a turn are put together after all of them are sampled, so a wheel keyed from 0 to 12.6 radians of `pitch` rolls twice. A value past what the field takes stops at its limit. Texts, entities and pictures cannot be keyed this way, and a track whose entity lacks the component does nothing. In a fade, a number only one of the two clips moves blends toward the value the entity has.

`animation_key` takes a whole field too: `channels=light_3d.color` keys its four parts. On an entity drawn in 3D its `place`, `turn` and `size` are `position`, `rotation` and `scale` with all their axes.

### Recording play into a clip

![A ball knocking over a stack of crates, recorded while the game played: every crate's keys in the Animation view, and the scene posed 0.9 seconds in](../media/takes.png)

What a game does can become a clip: a stack that falls, a door that a script opens, a light that flickers. While it plays, the round button beside the pin in a component's header records that component, and a second click stops. Everything recorded on one entity goes into one clip. When play stops, the scene gets it under that entity, all recorded clips as one step that undo takes back, and the Animation view opens the last one. Nothing is written to the scene before that.

The action is `play_take id=@N fields="position rotation"`, where `fields` takes components, single fields such as `light_3d.intensity`, or several with spaces between them:

| Argument | Default | Meaning |
| --- | --- | --- |
| `fields` | `position rotation` | what to record |
| `below` | false | records them on everything under the entity too, each found by its name |
| `record` | switches | `true` records, `false` stops |
| `name` | Take | the clip's name |
| `rate` | 30 | frames a second, no more than the game's own ticks |

Keys are thinned when play stops: a number that moves steadily keeps its ends and corners only, to within 0.2% of how far it moved, places and sizes to within 0.002 at the least, turns to within a quarter of a degree, and switches and choices keep the moments they changed. What never changed from its value in the scene is left out. Turns are recorded as yaw, pitch and roll on whichever reading is nearest the frame before, so something that tumbles does not flip on the way. Going back with the timeline takes the recorded frames after that tick with it.

A recorded clip does not start by itself. To play it, set it as the `clip` of the entity's `animator_2d`, and take away what moved the entity before, such as its `rigid_body_3d`, or both will move it. Entities the game made while playing are not recorded, because the scene has none to put the clip under, and neither are networked games.

## Animators

An `animator_2d` on a character's top entity plays its clips.

| Field | Default | Meaning |
| --- | --- | --- |
| `clip` | none | the clip playing |
| `next` | none | a clip to fade into |
| `time` | 0 | seconds into `clip` |
| `speed` | 1 | clip seconds a second; negative plays backward |
| `next_time` | 0 | seconds into `next` |
| `fade` | 0.25 | seconds the fade into `next` takes |
| `faded` | 0 | seconds of the fade gone by |
| `playing` | on | off keeps the times where they are; the pose is still applied |

On every fixed tick the built-in system `lathe_animate`, after flipbooks and 3D clips, takes the animators in stable-id order and for each:

1. Moves `time` on by the tick's step times `speed`, sending the events it passes, and wraps it or holds it at the ends. With a `next`, moves `next_time` on the same way and adds the step to `faded`.
2. Samples every track of the clip at `time` and writes the value to its entity's channel. During a fade each channel is blended from the clip to `next` by `faded` over `fade`; stepped channels switch half way. A channel only one of the two clips moves blends toward the bone's rest pose, or the value the entity has when it is not a bone.
3. When the fade is done, `next` becomes `clip` with its time, and `next` is cleared.

Then the reaching goals are solved ([above](#reaching-for-targets)), so IK works on the animated pose. Game code starts a fade by setting `next`, and `faded` and `next_time` to 0. A component of the game's own can hold the clips it switches between, set in the inspector:

```
struct [[lathe::component]] hero {

	lathe::entity idle;
	lathe::entity walk;

};

[[lathe::system ( tick )]]
void hero_walks ( lathe::query < lathe::animator_2d&, const hero& > heroes, const lathe::input& keys );

void game::hero_walks ( lathe::query < lathe::animator_2d&, const hero& > heroes, const lathe::input& keys ) {

	for ( auto [ animator, clips ] : heroes ) {

		lathe::entity wanted = keys.move.x != 0.0f ? clips.walk : clips.idle;

		if ( !( animator.clip == wanted ) && !( animator.next == wanted ) ) {

			animator.next = wanted;
			animator.next_time = 0.0f;
			animator.faded = 0.0f;

		}

	}

}
```

## Events

An event key in a clip sends an `animation_event_2d` when the animator's time passes it: `who`, the animator's entity; `clip`, the clip; `key`, the 32-bit FNV-1a hash of the event's name; and `time`, where it sits in the clip. Going forward, the events from the time before the tick up to (not including) the time after it are sent, so an event at 0 is heard on the first tick; a loop sends the events on both sides of its end, and a clip that does not loop sends one at its very end once. Game systems read them like collision events; `lathe::event_key ( "step" )` gives the key to compare. Game code names every component on this page through `sdk/lathe/lathe.h` ([scripting.md](scripting.md)).

## The Animation view

![The Animation view under the scene: a knight rigged from a Photoshop file, its Wave clip's keys per bone in the dopesheet and the forearm's angle in the curve view](../media/animation.png)

Window > Animation, or `view_show view=animation`, shows the Animation view (`src/workshop/views/animation`), a tab beside the Content view and the Console in the 2D workspace. It edits one clip at a time: the one `animation_edit` picked, under the entity whose `animator_2d` plays it.

The bar holds, from the left: a list of the clips under the animated entity (or under the selected entity's), which runs `animation_edit`; New clip (a page), which runs `animation_clip_create` for the animated entity or the selected one; Play, Record and Key (a plus), which run `animation_play`, `animation_record` and `animation_key` on the selected entity; and the playhead's time with its frame and the clip's frames. While keys are picked it also offers Linear, Step and Bezier, which set their curves, and Delete keys; each is one step for every picked key. Curves (an S, at the right) shows the curve view through `animation_curves`. The rows scroll with the wheel when they do not fit.

Below is the dopesheet. On the left is a row for each entity the clip moves, named after it, with a row under it for each of its channels, and Events at the bottom when the clip has any. On the right is the ruler, numbered in frames, and each key as a mark on its row: a diamond for a linear key, a square for a step and a dot for a bezier, in the accent tone when picked. An entity's row shows a mark wherever any of its channels has a key. The playhead runs down over everything, red while recording.

| Do | Does |
| --- | --- |
| Click or drag on the ruler | Moves the playhead, snapped to frames, posing the scene as it goes; letting go runs `animation_time` once |
| Click an empty part of the rows | Lets go of the picked keys and moves the playhead there |
| Drag over an empty part of the rows | Picks every key in the box, on all the rows it covers; Shift adds them to the picked keys |
| Turn the wheel over the ruler | Zooms in and out around the time under the pointer |
| Drag with the middle button, or turn the wheel sideways | Moves along the clip when it is zoomed in |
| Click a key | Picks it, Shift adds to the picked keys; a mark on an entity's row picks its keys on every channel at that frame |
| Drag a picked key | Moves every picked key, on all rows, by whole frames and never past the clip's ends; letting go runs `animation_keys_move` for each track, all one step |
| Ctrl+C, then Ctrl+V | Copies the picked keys, then puts them at the playhead, as far apart as they were, through `animation_keys_copy`, one step. Another clip can be picked in between |
| Ctrl+A, Delete | Picks every key of the clip; deletes the picked keys, one step |
| Double click a row | Keys its channels at that frame with the values the clip has there, through `animation_key_set`, one step |
| Click a channel's name | Shows it in the curve view; an entity's name selects the entity |

The shortcuts are the dopesheet's after a click in it, and the scene's again after a click elsewhere.

The curve view, under the dopesheet, draws the shown channel's value across the clip, its keys as marks and each bezier key's handles as small squares joined to the keys they shape. Dragging a key up or down changes its value and dragging a handle reshapes its curve; letting go runs `animation_key_set` or `animation_curve`, so each drag is one step.

Moving the playhead, editing keys and playing the clip pose the scene as the clip has it at the playhead, then solve the reaching goals; posing is not a step, and stopping leaves the pose. Play plays the clip in the scene at the editor's frame rate, looping or stopping at its end, without playing the game.

While Record is on, moving, turning or sizing an entity in the scene view also writes keys at the playhead for the channels the drag changed: `x` and `y`, `angle`, or `scale_x` and `scale_y`. The keys are in the same step as the drag, so one undo takes both back. An entity that is not under the animated entity, or that a path cannot find because it or one of its parents has no name or shares its name with a sibling, still moves, and the status bar says why no key was written.

Record also listens to the inspector and to the 3D handles. A field changed there, or by `field_set` or `morph_set`, writes keys for the parts that changed and leaves the entity's own value as it was, so recording never alters how the scene looks without the clip. While the Animation view is shown, each field that can be keyed has a round button at its right that keys it as it is; it takes the accent tone where the playhead is on a key.

What a clip does to these numbers is only shown, never kept: before every action, and so before saving and playing, they go back to the entity's own values, and the clip poses them again after. Changing one while Record is off changes the entity's own value, and the status bar says that the clip plays over it.

| Action | Does |
| --- | --- |
| `animation_clip_create id=@entity [name=Clip] [length=1] [rate=30] [loop=true]` | Makes a clip under the entity and gives the entity an `animator_2d` that plays it when it has none. Entity and Animation clip in the menu. One step |
| `animation_edit id=@clip` | Shows the clip in the Animation view with the playhead at its start. Needs the editor's window |
| `animation_time time=` | Moves the playhead, snapped to frames, and poses the scene. Needs the editor's window; not a step |
| `animation_play [playing]` | Plays or pauses the clip in the scene. Play and Play clip in the menu. Needs the editor's window |
| `animation_record [recording]` | Starts or stops recording. Edit and Record keys in the menu. Needs the editor's window |
| `animation_zoom [from=0] [to]` | Shows that stretch of the clip, in seconds, across the view; without times all of it. It works on a 3D clip's keys too. Needs the editor's window; not a step |
| `animation_curves [shown] [target=@entity] [channel]` | Shows or hides the curve view, of one entity's channel when given; for a 3D character it shows the joint chosen with `animation_edit_3d`. Needs the editor's window |
| `animation_key id=@entity [clip=@clip] [channels=all] [time]` | Keys the entity's channels as they are now: `all` is its place, turn and size; `place`, `turn` and `size` are each of those, or name channels such as `angle alpha picture` or `light_3d.intensity`. The clip and time are the Animation view's when left out. Shortcut K, Edit and Key in the menu. One step |
| `animation_key_set id=@clip target=@entity channel= time= value= [curve]` | Writes one key with a value: a number, or a picture's path or an event's name. A key already at that frame keeps its curve unless one is given. One step |
| `animation_key_delete id=@clip times="..." [target=@entity] [channel]` | Deletes the keys at those times, of one entity or channel when given. A track left with no keys goes. One step |
| `animation_keys_move id=@clip times="..." by= [target=@entity] [channel]` | Moves those keys later or earlier, snapped to frames. A key that would land on another, or past either end of the clip, is refused. One step |
| `animation_keys_copy id=@clip times="..." to= [target=@entity] [channel] [into=@clip]` | Copies those keys so that the first lands at `to`, in the same clip or another, taking the place of keys already there. A track the other clip lacks is made. Past the end of the clip it is refused. One step |
| `animation_curve id=@clip times="..." curve= [target=@entity] [channel] [handles="0.333 0 0.667 1"]` | Sets the keys' curves and bezier handles. One step |
| `animation_event id=@clip time= name=` | Puts an event on a frame. One step |

The picture above is a new project (`lathe new`) with `art/knight.psd`, a ten-layer knight drawn by a script for this page, after `entity_create_layers path=art/knight.psd pixels=42`, `rig_create`, `animation_clip_create name=Wave length=1.2`, five keys on each of five bones with `animation_key_set`, bezier curves on the arm and forearm and a `wave` event, all over MCP, then `lathe --editor --project Knight.lathe --act "view_move view=animation to=scene side=bottom" --act "animation_edit id=@<Wave>" --act "animation_time time=0.4" --act "animation_curves shown=true target=@<Forearm L> channel=angle" --select "Forearm L" --shot animation.png --size 1920x1080 --reference`. The knight's forearm sprite is selected, so the scene view's bar shows the weight brush's tools and the inspector its `skin_2d`.

## Characters from layered art

`rig_create id=@character [blend=false] [columns=1] [rows=1]` gives a character made of sprites, such as one `entity_create_layers` made from a Photoshop file ([importing.md](importing.md#characters-from-layered-art)), a bone chain, as one step:

1. Each sprite under the character is a part, with the box it covers in the world.
2. The largest part is the root. Its bone runs from the middle of its bottom edge to the middle of its top, as a body's runs from the hips to the neck.
3. The other parts are taken from the largest down, and each hangs from the part already placed that it overlaps most, or the nearest one when it overlaps none. So a forearm hangs from the upper arm rather than from the body, because the upper arm is larger and was placed first.
4. A part's bone runs along its longer side. It starts at the end that overlaps its parent more; when both ends overlap it as much, as with an arm drawn against the side of the body, a tall part hangs from its top end and a wide part from the end nearer its parent. Where the overlap covers less than half the part, the joint is in the middle of the overlap, so a head turns about its neck and a leg about its hip.
5. The bones are made under a new entity named Skeleton beside the layers, each named after its sprite (a `/` in a name becomes `-`), with their rest pose where they start.
6. Each sprite is bound to its bone with a `skin_2d`, so it moves whole with it. With `blend=true` it also leans on its parent's bone by automatic weights on a `columns` by `rows` mesh, so the picture bends at the joint.

A character that already has bones is refused, and so is an entity with no sprites under it.

## Sprite shapes

A `morph_2d` beside a `sprite_2d` holds up to 64 named shapes of the sprite's own points: where each point goes when that shape shows whole. Every shape has a weight, 0 for not at all, and they add up, so a face can smile and wink at once. No bones are needed; a sprite that has them bends its shapes along with them. The points are the grid of the sprite's `skin_2d`, which `morph_add` gives it, 8 by 8 cells unless told otherwise. When the grid changes the shapes are fitted to the new one.

In the inspector a Morph 2D lists the sprite's shapes, one a row: drag or type the weight, set it back to 0, take the brush up for that shape, or remove it. The plus above them adds one. While the brush is held the points are drawn as dots, from blue where the shape leaves them to red where it moves them most, and a drag in the 2D scene view pulls the points under the ring along, most at its middle. The number in the bar is the ring's radius in units; it starts at one and a half of the sprite's cells. Smooth evens them with their neighbors and Reset brings them back to rest. A shape at 0 is set to 1 when the brush is taken up for it, so the change can be seen. A drag is one step.

![A jelly pulled into a smile: the points of its shape in the scene view, red where they moved most, with the brush's ring over its mouth and its two shapes listed in the inspector](../media/sprite-shapes.png)

A clip keys a weight by the shape's name: the channel is `morph_2d.Smile`, as `morph_3d.Smile` is for a model, and the diamond in the shape's row sets a key. Game code sets it with `set ( "Smile", 0.8f )` on the component, which takes the same calls as a [morph_3d](#morph-targets). `amount` scales all the shapes together.

| Action | Does |
| --- | --- |
| `morph_add [id=@sprite] [name] [columns=8] [rows=8]` | Adds a shape that rests, with the components it needs. One step |
| `morph_set id=@sprite name= value=` | Sets a shape's weight; 0 without `value`. One step |
| `morph_rename id=@sprite name= to=` | Renames a shape and keeps its weight. Keys for the old name no longer move it. One step |
| `morph_drop id=@sprite name=` | Removes a shape and its weight. One step |
| `morph_brush [mode=pull\|smooth\|reset] [name] [radius] [strength]` | Takes the brush up for a shape of the selected sprite, or puts it down. Needs the editor's window |
| `morph_pull id=@sprite name= x= y= [across=0] [up=0] [radius=0.5] [strength=1] [mode=pull]` | Uses the brush once at a place in the world, for scripts and agents. One step |

`shapes` is one buffer, little-endian: the grid's columns and rows as 32-bit counts, then for each line of `names` two 32-bit floats a point, bottom row first, how far the shape moves it across and up as a part of the sprite's size. A buffer of any other length moves nothing, and the inspector says why.
## Painting weights

Pick a skinned sprite and choose Add weight, Remove weight or Smooth weights in the scene view's bar, or run `weights_brush`. While the brush is held the skin's points are drawn as dots colored by how much they lean on the picked bone, from blue for none through yellow to red for all of it, the picked bone is drawn thick in the accent tone, and a ring shows the brush's reach under the pointer. The list beside the buttons picks the bone, through `weights_pick`.

A drag paints: each frame it dabs every point within the reach, by the brush's strength times the square of how near the point is to the middle. Adding raises the point's weight on the bone and lowers its other weights in proportion, removing does the opposite, and smoothing moves its weights toward the mean of its neighbors in the grid. The four strongest weights are kept, rounded to add up to 65,535 again. The whole drag is one step, "Paint weights". The brush paints the skin where it is drawn now, so a posed character is painted where it stands.

| Action | Does |
| --- | --- |
| `weights_brush [mode=add\|remove\|smooth]` | Takes up the weight brush in that mode, or puts it down when it is already held in that mode. Edit and Weight brush in the menu. Needs the editor's window |
| `weights_pick bone=@id [radius] [strength]` | Picks the bone the brush paints, and its reach in units and its strength from 0 to 1. Needs the editor's window |
| `weights_paint id=@sprite bone=@id x= y= [radius=0.5] [strength=0.5] [mode=add]` | One dab at a place in the world, for scripts and agents. A bone the skin does not follow, and a dab that reaches no point, are refused. One step |

The move tool (W) puts the brush down.

# 3D animation

Skeletal animation for 3D models: skins and morph targets read from glTF and FBX files and drawn on the graphics card (`src/graphics/skinning`).

## Skins

A model's skeleton is its nodes. A skin names some of them as joints and gives each an inverse bind matrix, the matrix that takes a point of the mesh as it was modeled into the joint as it stood then. Each vertex of a skinned mesh leans on up to four joints with weights.

| Read from | glTF | FBX |
| --- | --- | --- |
| Joints and their hierarchy | `skins[].joints`, the nodes' `children` | the clusters' bones, the models' parents |
| Rest pose | each node's `translation`, `rotation` and `scale`, or `matrix` | each model's local transform |
| Inverse bind matrices | `inverseBindMatrices`, one 4 by 4 float matrix a joint; the identity when left out | each cluster's `Transform` and `TransformLink` |
| Weights | `JOINTS_0` and `WEIGHTS_0`, and `JOINTS_1` and `WEIGHTS_1` when there are eight | each cluster's `Indexes` and `Weights` |

Of a vertex's influences, the four strongest are kept, strongest first, and scaled to add up to one; a glTF vertex whose weights are all zero follows the first joint it names, and an FBX point no cluster names follows its mesh's node. A skinned mesh's own node place is set aside, as glTF has it: its joints alone put it in the world. A skin of more than 1,024 joints, a joint that is not a node, a vertex naming a joint past its skin's, or joints that are not four unsigned bytes or shorts, make the file refuse to load with the reason.

The graphics card bends the mesh. For each model and pose a frame writes, once, every joint's matrix (its place in the model now times its inverse bind matrix) as three rows of four floats into one storage buffer. Each skinned instance carries the index of its first joint, and the vertex shader blends its four joints' rows by its weights, then moves the point, its normal and its tangent by the blend:

```
point in the model = sum over its joints of weight * ( joint now * inverse bind ) * point as modeled
```

Entities showing the same model in the same pose share one set of matrices in a frame, and the sun and lamp shadow passes draw the bent mesh with the same matrices, so shadows bend with it. The processor reference runs the same shader, and a mesh it bends covers exactly the pixels of the same mesh bent on the processor and drawn as it stands; Vulkan matches the reference but for a few pixels on the mesh's edges.

## Morph targets

A glTF mesh's `targets` are read as morph targets: for each target, a move for every point (`POSITION`) and, when given, a change to every normal (`NORMAL`). The node keeps one weight a target, from the node's `weights`, else the mesh's, else zero, and the targets' names from the mesh's `extras.targetNames` when the file has them. A clip channel whose path is `weights` moves them, with step, linear or cubic spline keys; a mesh with more than 256 targets, or a weights channel on a node without targets, is refused.

An FBX mesh's blend shapes are read the same way: each blend shape channel is a morph target with the channel's name, starting at the channel's percentage, and the curves of an animation stack that move the percentages move the weights. A channel with shapes on the way to its full one has a target for each, named after the channel and the percentage it is reached at (`Open 40`, then `Open`), and the weights go from one to the next. Shapes that give no change to the normals leave them alone. A shape that moves a point the mesh does not have, and a mesh with more than 256 shapes, are refused with the shape's or the mesh's name.

When any weight of a drawn model is not zero, its points are written for the frame with each target's moves added, times its weight, and the normals made whole again; a skinned mesh's targets are added before it is bent, in the space it was modeled in. The weights come from the clip playing, or from the drawn item's own list when a system sets one (all the model's weights, node by node in file order).

A `morph_3d` beside the `model_3d` sets targets by name over whatever the clips do, so a game or a level designer can close an eye, open a mouth or fatten a body without a clip:

| Field | Default | Meaning |
| --- | --- | --- |
| `amount` | 1 | how much of the set weights is used: 0 leaves the clips' weights, 1 replaces them, between blends |
| `keys`, `values` | none | up to 64 targets and their weights; a target not listed keeps the clip's weight, or the model's own |

```
void game::faces_smile ( lathe::query < lathe::morph_3d&, const mood& > faces ) {

	for ( auto [ face, one ] : faces )
		face.set ( "Smile", one.happy );

}
```

`set` says false when 64 other targets are set already, `get` reads one back and `clear` hands it back to the clips. Meshes of one model that name a target alike, such as a head and its teeth, move together, and a target the file does not name is called by its number on its mesh: `Target 1`, `Target 2`. A weight may go below 0 or above 1.

In the inspector a Morph 3D lists the model's targets by name, one a row: drag or type a weight, and the arrow at the end hands the target back to the clips. `morph_set id=@N name= value=` does the same, adding the component when the entity has none; without `value` it clears the target. Each is one step.

![One head three times: as modeled, smiling, and with its cheeks puffed and brows raised, the smiling one's targets listed in the inspector](../media/morphs.png)

## Flesh

Skin that only follows its joints loses volume where they bend: elbows flatten, a twisted forearm thins like a wrung cloth, and the inside of a knee passes through itself. Flesh corrects that. `flesh_make id=@N`, or Make flesh in the Body page, bends every joint of the model many ways, lets the skin around it settle to its own lengths and volume with its two halves pressed together instead of crossing, and finds the few shapes that make up most of what the settling did. A small network for each joint then learns how much of each shape a bend needs.

What it learned is kept in a `.flesh` file beside the model, `art/hero.flesh` for `art/hero.glb`, and every character with that model is drawn with it, in the editor and the game, whatever poses it: clips, state machines, rigs, ragdolls. A joint at rest corrects nothing, so the model looks as it was modeled. Only what is drawn changes; hits, ragdolls and joints do not.

![The same body in the same pose: on the left bent by its joints alone, on the right with flesh, its elbow and knee keeping their thickness](../media/flesh.png)

The picture is `lathe --editor --project Walker.lathe --scene bend.scene --view game --play-ticks 3 --shot flesh.png --size 1920x1080`.

| Argument | Default | Meaning |
| --- | --- | --- |
| `poses` | 256 | how many ways each joint is bent, 16 to 512; three in four are near what the model's clips do with the joint, when they move it |
| `shapes` | 8 | the most shapes a joint may have, 1 to 12 |

- Every fourth pose is held back from the learning. The share of the error left in those is told by `flesh_read` for each joint, and the Body page shows how much of the settling is kept on average.
- A joint bent farther than any pose it learned from is corrected as at the widest it knows. Give the model a clip that bends its joints as far as the game will, such as a deep squat, before making flesh.
- Joints that hardly move their skin, like those of a robot, get nothing, and a model where none does is refused.
- The same model gives the same file on every machine and any number of cores.
- The file belongs to the model's points and weights. When the model is exported again with others, the flesh is left out and the Body page says to make it again.
- A character with flesh has the points around its bent joints corrected on the processor for every pose drawn, as with morph targets. Leave it out for crowds.
- `flesh_remove id=@N` deletes the file. Making and removing are each one step, and undo brings the file back to the last byte.

## Outfits

An outfit dresses one body in other models, changes its shape and colors it, and draws the result as one model with one picture. A character's model is then an `.outfit` file instead of a `.glb`; its clips, state machine, ragdoll and everything else on this page go on working, since the skeleton is the body's.

```json
{
	"body": "hero.glb",
	"page": 2048,
	"slots": [
		{ "name": "Hat", "usual": "Cap", "choices": [
			{ "name": "Cap", "model": "hats/cap.glb", "hides": [ "Hair" ] },
			{ "name": "Hood", "model": "hats/hood.glb", "hides": [ "Hair", "Ears" ] }
		] }
	],
	"shapes": [ { "name": "Belly", "usual": 0, "low": 0, "high": 1 } ],
	"tints": [ { "name": "Skin", "materials": [ "Skin", "Lips" ], "usual": "c08a5e" } ]
}
```

| Part | Meaning |
| --- | --- |
| `body` | the model all else is worn over; its path, like those of the pieces, starts at the outfit's folder |
| `page` | the widest the shared picture gets, in pixels, 64 to 4096 and doubling; 2048 if not given |
| `slots` | places something is worn, one choice at a time or none. `hides` names the materials not drawn while a choice is worn, so skin does not show through a sleeve; a choice without a `model` only hides |
| `shapes` | morph targets set for good, on the body and on every piece that has targets of the same name. `morphs` names them; without it, the one with the shape's own name |
| `tints` | a color that materials on the body and the pieces are multiplied by. `materials` names them; without it, the one with the tint's own name |
| `usual` | what is worn, how far a shape goes or which color it has where a character does not say otherwise |

![Four characters from one outfit: shirts and jackets, trousers and shorts, a cap, bare feet, and other builds and skin](../media/outfit.png)

The picture is `lathe --editor --project Walker.lathe --scene dressed.scene --view game --play-ticks 2 --shot outfit.png --size 1920x1080`.

A name belongs to one slot, shape or tint only. What a character wears that is not usual is part of its model's path, `art/hero.outfit?Hat=Hood&Belly=0.400`, so it is saved, copied, undone and rewound with the scene, and characters that wear the same share one model.

A piece is a model made over the same body: its joints are found on the body by their names, and joints of its own, a feather on a cap, are added below the ones they hang from. A piece without a skin goes with the joint it is placed under.

Everything solid is drawn with one picture, and one call where it is all single-sided; see-through materials keep their own. A picture that repeats over its surface is laid down as often as the surface repeats it, up to four times each way; one that repeats more keeps a picture of its own.

**Component › Outfit** makes one around the selected character's model. The inspector then lists the slots, shapes and tints below the model's path; what is picked changes this character alone, and **Keep as usual** writes it to the file for all. **Edit** shows what the file offers: **Add...** picks a model for a slot, and the fields below name new slots, shapes and tints.

![A dressed character in the scene view, with its slots, shapes and tints below its model's path in the inspector](../media/outfit-inspector.png)

The picture is `lathe --editor --project Walker.lathe --scene fitting.scene --select Ben --act view_frame --act "animation_preview_3d id=@5 clip=Stand time=0.5" --shot outfit-inspector.png --size 1920x1080`.

| Action | What it does |
| --- | --- |
| `outfit_new id=@N` | Makes an outfit beside the character's model and gives it to the character |
| `outfit_wear id=@N name= value=` | Changes what is in a slot, how far a shape goes or a tint's color, for this character; an empty `value` leaves a slot bare |
| `outfit_usual id=@N` | Makes what it wears the outfit's usual |
| `outfit_piece id=@N slot= choice= model= hides=` | Adds a choice to a slot or changes it |
| `outfit_shape id=@N name= morphs= usual= low= high=` | Adds a shape or changes it |
| `outfit_tint id=@N name= materials= usual=` | Adds a tint or changes it |
| `outfit_remove id=@N name= choice=` | Takes out a slot, a shape, a tint or one choice |
| `outfit_read id=@N` | Gives the outfit and what is worn as JSON |

Each is one step to undo. A game changes clothes with a `wear_3d` on the character:

```cpp
wear.wear ( "Hat", "Hood" );
wear.shape ( "Belly", 0.4f );
wear.tint ( "Skin", 0x8d5a3cu );
```

It holds 32 names, and what is not named stays as the scene has it. In a networked game the server sets it on an entity with a `net_entity`, and every player sees it worn. A new look is put together from its files when it is first drawn, which takes longer than a frame for large models; change clothes behind a menu or a fade.

## 3D clips
A glTF file's `animations` and an FBX file's animation stacks (takes) are the model's clips, each with its name and length. A clip is a list of channels; each moves one node's translation, rotation or scale, or one mesh node's morph weights, with keys of one kind:

| Keys | Between two keys |
| --- | --- |
| Step | holds the first key's value |
| Linear | a straight line; rotations go along the sphere (spherical linear interpolation), the short way round |
| Cubic spline | the cubic Hermite curve through the two values with the out tangent of the first and the in tangent of the second, both times the gap between the keys; rotations are made unit length again |

Before its first key a channel holds the first value, after its last the last. FBX curves are sampled at the file's frame rate into linear or stepped channels when read.

A model's skeleton is all its nodes: each joint has its name, its parent and its rest place, rotation and scale, and the joints are ordered parents first. Nodes nested more than 64 deep, or that loop, make the skeleton refuse. A pose is a place, rotation and scale for every joint and a value for every morph weight; kept in a scene it is 40 bytes a joint (three, four and three 32-bit floats) followed by 4 bytes a weight.

## Keying joints

A `.motions` file beside the model, such as `art/hero.motions` for `art/hero.glb`, holds what was keyed in the editor. It changes the model's clips joint by joint and adds clips of its own; the model's file is never written to, so it can be exported again without losing any of it.

```json
{ "clips": [ { "name": "Walk", "length": 1, "tracks": [
	{ "joint": "Head", "channel": "turn", "keys": [
		{ "time": 0, "value": [ 0, 0, 0, 1 ], "curve": "smooth" },
		{ "time": 0.5, "value": [ 0, 0.342, 0, 0.94 ], "curve": "bezier", "handles": [ 0.4, 0, 0.6, 1 ] }
	] }
] } ] }
```

A clip with the name of one the model has takes that clip's place for the joints and channels it names, and its length; everything else in the clip stays as the model has it. A clip with a new name starts from the rest pose. A track is one joint's `move`, `turn` or `size`, its values a place, a rotation as `x y z w` or a size. A joint the model does not have is passed over.

| Curve | From a key to the next |
| --- | --- |
| `linear` | a straight line, rotations along the sphere; the one used when none is named |
| `step` | holds the value until the next key |
| `bezier` | eases along the curve through `handles`, `x y x y`: `x` is the share of the time, from 0 to 1, and `y` the share of the way, which may leave 0 to 1 to overshoot |
| `smooth` | runs through the keys without a corner, and never past a key that is higher or lower than both its neighbors |

Eased and smooth stretches are sampled 60 times a second when the file is read and packed like every other clip, so they play at the same cost. Models that [borrow](#bodies-and-borrowed-clips) from this one get the changed clips. The file is watched: a change made outside the editor is seen at once, and one that cannot be read leaves the model its own clips and is not written over.

| Action | What it does |
| --- | --- |
| `motion_key_set id=@N clip= joint= channel= time= value=` | Keys a joint at a time. `value` is three numbers, for `turn` degrees about x, y and z; without it the joint is keyed as the clip has it then |
| `motion_key_delete id=@N clip= joint= channel= times=` | Takes keys out. A track keeps at least one |
| `motion_keys_move id=@N clip= joint= channel= times= by=` | Moves keys in time |
| `motion_keys_copy id=@N clip= joint= channel= times= to= into_joint= into_clip=` | Copies keys so that the first lands at `to`, on another joint or in another clip when named |
| `motion_curve_set id=@N clip= joint= channel= times= curve= handles=` | Sets how those keys go on to the next |
| `motion_keys_thin id=@N clip= joint= channel= within=` | Drops the keys a straight line between the others gives back, within half a degree or 0.002 units unless `within` says otherwise. Eased and held keys stay |
| `motion_track_reset id=@N clip= joint= channel=` | Gives a joint the model's own keys back |
| `motion_clip_create id=@N name= length= from=` | Makes a clip, empty or a copy of another |
| `motion_clip_length id=@N clip= length=` | Makes a clip longer or shorter |
| `motion_clip_delete id=@N clip=` | Deletes a clip made here, or drops every change to one of the model's own |

Each is one step to undo. `clip` left out is the clip the Animation view shows; `joint` takes several names separated by commas, and it and `channel` left out mean every joint and all three channels that have keys. The first change to a joint copies the model's keys for that channel into the file, as they are; cubic spline keys come as linear ones close enough to follow the curve within 0.0005. Morph weights are not keyed here.

### In the Animation view

![A wave keyed over a standing clip: the right forearm's Turn row open in the Animation view, its values in the bar and the pose in the scene](../media/joint-keys.png)

With a clip of the character shown, each row is a joint and each mark a key; the arrow in front of a joint opens its Move, Turn and Size. Rows keyed in the `.motions` file have bright marks, rows as the model has them dim ones, and a mark's shape tells its curve as in 2D. New clip, at the end of the clip choice, makes an empty clip. All joints lists the joints the clip does not move too, as an empty clip does from the start. Clicking a row's name chooses it and clicking it again lets it go; with no row chosen the bar has the clip's length and what is done to all of it.

| To | Do this |
| --- | --- |
| Key a joint | Double-click its row at the time, or press Key for the time under the playhead |
| Set a value | Pick the row by its name, then drag or type x, y and z in the bar. The scene follows the drag, and letting go keys it |
| Pick keys | Click one, or drag a box from an empty place; Shift adds to what is picked, Ctrl+A picks the chosen row's |
| Move keys | Drag any picked one; they land on hundredths of a second |
| Copy keys | Ctrl+C, then Ctrl+V at the playhead. Keys from one joint go to the joint chosen when pasting |
| Shape them | Choose Linear, Step, Bezier or Smooth in the bar |
| Thin a clip with a key at every frame | Thin in the bar, for the chosen row or, with none chosen, the whole clip |
| Delete keys | Delete, or Delete keys in the bar |
| Go back to the model's keys | Reset keys for the chosen row, Drop changes for the whole clip |
| Look closer | Turn the wheel over the ruler to zoom where the pointer is; drag with the middle button to move along |

![The right forearm's turn as three curves under its keys: z swings between -30 and -75 degrees along bezier handles while x and y stay near 0](../media/joint-curves.png)

Curves, at the bar's right, shows the chosen row's x, y and z as curves under the keys, in the colors of the scene's axes; for a joint's own row it is its turn, in degrees. A turn past a half circle goes on as one line. Beside them stand the values under the playhead and the highest and lowest value shown.

| To | Do this |
| --- | --- |
| Change one value of a key | Drag its mark on that curve up or down. The scene follows, and letting go runs `motion_key_set` |
| Bend the curve | Choose Bezier for the key, then drag the small squares; letting go runs `motion_curve_set`. A key has one pair of handles for x, y and z together |
| Hide or show a curve | Click its letter; the others then use the whole height |

Everything goes through the actions above, a drag of many keys as one step. The four shortcuts are the keys' own after a click in the view, and the scene's again after a click elsewhere. `animation_edit_3d id=@N clip= joint= channel=` opens a joint from the console.

The wave is a copy of the standing clip, thinned, with the arm keyed up and the forearm's five swings set to `smooth`. The picture is that clip with `lathe --editor --project Walker.lathe --scene press.scene --select Walker --act view_frame --act "animation_edit_3d id=@4 clip=Wave time=1 joint=\"Forearm R\" channel=turn" --shot joint-keys.png --size 1920x1080`. The picture of the curves is the same clip with the swings set to `bezier` with handles `0.4 0 0.6 1`, the view moved below the scene with `view_move view=animation to=scene side=bottom`, and `animation_curves shown=true`.

## Packing clips

Clips are packed for playing. Each channel is packed on its own, within a stated error:

| Channel | Error |
| --- | --- |
| Translation | 0.5 mm (0.0005 units) |
| Rotation | 0.001 radians |
| Scale | 0.0005 |
| Morph weights | 0.002 |

1. Cubic spline channels, and linear rotations, are sampled at each key and then halved again and again (up to ten times between two keys) until a straight line between neighboring samples is within a quarter of the error of the curve at the quarter, half and three quarter points. Step and linear channels keep their keys.
2. Keys a straight line between their neighbors gives back within half the error are dropped, checked at every dropped key and half way between them; a stepped channel keeps only the keys where its value changes; a channel that never leaves its first value within the error keeps one key.
3. Each kept value is stored as a 16-bit step of the channel's range when that step is under an eighth of the error, and as a 32-bit float otherwise. A rotation's four parts are always stored as 16-bit steps between -1 and 1 and made unit length again when read.

Packed rotations blend between keys by normalized linear interpolation, which is far cheaper than spherical interpolation; the packing measures every choice against the clip's true curve, so the result stays within the error. A two second clip of 60 joints moving every channel at 30 keys a second packs from 251,760 bytes to 95,894, sampled 4,000 times and at every key within 0.25 mm and 0.0006 radians.

## Bodies and borrowed clips

A model with a human body can use the clips of any other such model, whatever their joints are called, however long their arms and legs are and whichever pose they rest in.

The engine reads which joint is which part of the body from the joints' names: hips, neck and head, and on each side the shoulder, arm, forearm, hand, thigh, shin, foot, toe and three joints each of the thumb and the index, middle, ring and little finger, 49 parts in all. The usual ways of naming joints are known, such as `LeftForeArm`, `lowerarm_l`, `L_Elbow` and `Forearm L`. The spine is every joint between the hips and the neck. Fingers, toes, shoulders and the neck may be missing.

A `.body` file beside the model, such as `art/hero.body` for `art/hero.glb`, says what the names do not, and which models to borrow clips from:

```json
{
	"parts": { "left hand": "Paw.L", "right hand": "Paw.R", "head": "" },
	"borrow": [ "art/walks.glb" ]
}
```

A part put on an empty name has no joint. The borrowed clips join the model's own when it is loaded, under their own names, so animators, state machines and the Animation view use them like any other clip; where both models have a clip of the same name the model keeps its own. The files are watched: a change to either model or its body file is seen at once in the editor.

Fitting a clip compares how both models rest. The bodies are turned to face the same way and each limb of one is lined up with the same limb of the other, so a model resting with its arms out and one resting with them lowered still raise their arms equally high. Every joint then turns as its counterpart turns. A spine with more or fewer joints shares out the same bend over its length. The hips travel by the ratio of the two bodies' leg lengths, and each foot is put back where the first body's foot was, by the same ratio, so feet stay on the ground when thighs and shins differ in proportion. A clip is fitted at 60 poses a second and then packed like the others.

![A short, wide figure walking with a clip borrowed from the tall one behind it, its body's parts and joints in the Animation view](../media/body.png)

The figures here and in the pictures below have the skeleton and the clips of the one the self-tests build, 60 joints, under capsule bodies drawn by a script for this page. The clips are on the tall one; the short one's body file borrows them. The picture is `lathe --editor --project Walker.lathe --select Stocky --act view_frame --act body_edit --act "animation_preview_3d id=@5 clip=Walk time=0.1" --shot body.png --size 1920x1080`.

In the Animation view, **Body** shows the parts with their joints on the left, the joints to pick from in the middle and the models borrowed from on the right. `body_part_set`, `body_borrow` and `body_borrow_stop` are the same steps as commands, each undone like any other edit; `body_read` gives the body as JSON, with what keeps a model from being borrowed.

### Hands that touch the body

A hand on the hip, on the chest or on a knee rests on the skin of the first body, and the second may be thicker or thinner there. The engine measures the hips, the trunk, the head and the thighs of both bodies from their skins, sees where on them a hand is, and moves the hand to the same place on the other body, with the elbow following. Nearer than about a seventh of a leg's length it begins to count, and on the skin it counts in full, so a hand that comes near and leaves again moves smoothly. Two hands held together, clapping or around a handle, stay as close as they were by the size of the body. Arms resting on arms, and hands on shins and feet, are not looked at.

![The first body with a hand on its hip and one on its chest, and a thicker body borrowing the clip twice: with touch at 0 the hand sinks into the hip, with touch at 1 it rests on it](../media/touch.png)

The picture is `lathe --editor --project Walker.lathe --scene hands.scene --view game --play-ticks 2 --shot touch.png --size 1920x1080`.

### Adjusting the fit

Where a fitted clip still needs a change, `fits` in the `.body` file makes it for all the clips of one model at once:

```json
{
	"borrow": [ "art/walks.glb" ],
	"fits": [ {
		"of": "art/walks.glb",
		"rise": -0.04,
		"apart": 0.1,
		"parts": [ { "part": "left arm", "turn": [ 0, 0, 12 ] }, { "part": "neck", "weight": 0.5 } ]
	} ]
}
```

| Field | Default | Meaning |
| --- | --- | --- |
| `travel` | 1 | times the hips and feet travel along the ground, on top of the ratio of the legs |
| `rise` | 0 | meters the hips are higher; the feet stay where they are, so the knees bend or straighten |
| `apart` | 0 | meters the feet are farther apart |
| `touch` | 1 | how much of the way hands are moved to touch this body, 0 to 1 |
| `parts` | | for a part, `weight`, how much of the movement it takes from 0 to 1, and `turn`, degrees about the model's x, y and z it and everything below it are turned |

In the Body page, **Fit** beside a borrowed model shows these for the whole body and for the part picked on the left. `body_fit_set`, `body_fit_part_set` and `body_fit_reset` do the same as commands, each one step to undo, and `body_read` lists what is changed.

![The Fit page of a borrowed model: travel, hips, feet and touch for the whole body, and the picked part's own values](../media/fit.png)

### Borrowed faces

A borrowed clip brings its face along, also where the two faces are controlled differently: one by many morph targets and the other by a few, or by a jaw joint and eye joints. A model with no hips, such as a head on its own, gives and takes only the face.

A control is a morph target, or one way a joint below the head turns or moves. A joint's turns are in degrees and its moves in meters, about and along the axes of the model rather than those of the joint, measured from how the model rests: `turn_x` is a nod whichever way the joint itself points, and opens a jaw where it is positive.

Controls are paired by the words in their names, in any order and with `L` for left and `R` for right, so `jawOpen` drives `Open jaw` and `mouthSmileLeft` drives `Smile_L_mouth`. A target that opens the jaw turns the other model's jaw joint, and a jaw joint sets the other model's target. Controls without a counterpart rest.

Where the names do not tell, a table in the `.body` file does. It takes the place of the pairs found by name for that one model:

```json
{
	"borrow": [ "art/actor.glb" ],
	"faces": [ {
		"of": "art/actor.glb",
		"rows": [
			{ "to": "Jaw", "channel": "turn_x", "from": [ { "of": "jawOpen", "most": 18 } ] },
			{ "to": "Grin", "from": [ { "of": "mouthSmileLeft", "most": 0.5 }, { "of": "mouthSmileRight", "most": 0.5 } ] }
		]
	} ]
}
```

| A source | Default | Meaning |
| --- | --- | --- |
| `of` | | the morph target or joint it reads |
| `channel` | `weight` | `weight` for a morph target; `turn_x`, `turn_y`, `turn_z`, `move_x`, `move_y` or `move_z` for a joint |
| `low`, `high` | 0, 1 | the values read between which it works; past them it holds. `high` may be below `low` |
| `least`, `most` | 0, 1 | what it sets at `low` and at `high` |

A row's sources are added up. A row's own `channel` says the same of the control it sets.

![One performance on two faces: morph targets on the left, a jaw joint and brow joints on the right](../media/faces.png)

The picture is `lathe --editor --project Walker.lathe --scene perform.scene --view game --play-ticks 70 --shot faces.png --size 1920x1080`.

In the Body page, **Face** beside a borrowed model shows its table in place of the parts: every control of this face with what drives it on the left, and the ranges of the picked one in the middle. **Add a source** lists the controls that move in the other model's clips. The first change writes down the pairs found by name and goes on from there; **Pair by names** drops the table again. `face_map_set`, `face_map_remove` and `face_map_reset` do the same as commands, each one step to undo, and `face_map_read` gives the table as JSON with the range every control moves over.

![The Face page: the puppet's jaw and brows with the targets that drive them](../media/face-table.png)

## 3D animators

A character is an entity with a `model_3d`, a `skeleton_3d` and an `animator_3d`. On every fixed tick the built-in system `lathe_animate`, after the 2D animators, takes the 3D animators in stable-id order, poses each from its clips and writes the pose into its `skeleton_3d`; the drawer bends the model to that pose. Poses, times, fades and the state of each machine are plain bytes in the scene, so characters save, undo, rewind and replay with everything else, and the same inputs give the same bits on Windows and Linux, in debug and release builds.

| `skeleton_3d` | Meaning |
| --- | --- |
| `pose` | the pose, 40 bytes a joint and 4 a morph weight ([above](#3d-clips)); written by the animator |
| `before` | the pose at the end of the tick before, kept at the start of each tick |
| `joints`, `weights` | how many joints and morph weights the pose holds |
| `moved` | the root motion of the last tick, in the model's space |

| `animator_3d` | Default | Meaning |
| --- | --- | --- |
| `machine` | empty | a state machine file in the game's folder, below; empty plays `clip` |
| `clip` | empty | without a machine, the clip playing; empty plays the model's first |
| `next` | empty | without a machine, a clip to fade into |
| `time`, `next_time` | 0 | seconds into `clip` and `next` |
| `speed` | 1 | clip seconds a second, for the whole animator |
| `fade`, `faded` | 0.25, 0 | seconds a fade into `next` takes, and how far it has gone |
| `loop` | on | without a machine, whether `clip` wraps or holds at its ends |
| `playing` | on | off keeps every time where it is; the pose is still written |
| `root_motion` | off | takes the root's travel out of the pose and moves the entity by it |
| `keys`, `values` | none | up to 16 parameters for the machine, each a name's key and its value |
| `state` | empty | the machine's state, written by the animator |

When the game draws between two ticks ([simulation.md](simulation.md)), each character is drawn in the pose between `before` and `pose` by how far the frame is from the last tick to the next, every joint's place and size blended in a line and its turn by normalized linear interpolation, so characters move smoothly at any frame rate.

When the thread that runs the tick has started a pool of workers (`src/jobs/pool`), characters are posed on all of them, eight at a time, and in the same bits however many there are; otherwise on that thread alone. A joint that a clip keeps still is worked out once, when the model is loaded, so posing a character costs as much as the joints that move.

Without a machine the animator plays `clip` like the 2D one: game code fades by setting `next`, and `next_time` and `faded` to 0; when the fade is done `next` becomes `clip`. Clips are found by name in the model's file and packed when it is first loaded.

Game code sets a machine's parameters by name, through the SDK:

```
struct [[lathe::component]] runner {

	float top_speed = 4.0f;

};

[[lathe::system ( tick )]]
void runners_move ( lathe::query < lathe::animator_3d&, const runner& > runners, const lathe::input& keys );

void game::runners_move ( lathe::query < lathe::animator_3d&, const runner& > runners, const lathe::input& keys ) {

	for ( auto [ animator, one ] : runners ) {

		animator.set ( "speed", keys.move.y * one.top_speed );

		if ( keys.buttons & 1u )
			animator.fire ( "jump" );

	}

}
```

## State machines

A state machine is a JSON file in the game's folder, such as `hero.machine`, named by `animator_3d.machine` and shared by every character that names it. It holds parameters, layers of states and transitions, and events:

```
{
	"parameters": [ { "name": "speed", "value": 0 }, { "name": "jump", "kind": "trigger" } ],
	"root": "Hips",
	"layers": [ {
		"name": "Base",
		"start": "Idle",
		"states": [
			{ "name": "Idle", "clip": "Idle" },
			{ "name": "Move", "x": "speed", "points": [ { "clip": "Walk", "x": 1.4 }, { "clip": "Run", "x": 4 } ] },
			{ "name": "Jump", "clip": "Jump", "loop": false }
		],
		"transitions": [
			{ "from": "Idle", "to": "Move", "when": [ { "parameter": "speed", "test": "above", "value": 0.1 } ], "blend": 0.25 },
			{ "from": "any", "to": "Jump", "when": [ { "parameter": "jump", "test": "set" } ], "blend": 0.1 },
			{ "from": "Jump", "to": "Idle", "exit": 0.9, "blend": 0.2 }
		]
	} ],
	"events": [ { "clip": "Walk", "time": 0.5, "name": "step" } ],
	"marks": [
		{ "clip": "Walk", "time": 0, "name": "left" }, { "clip": "Walk", "time": 0.5, "name": "right" },
		{ "clip": "Run", "time": 0.1, "name": "left" }, { "clip": "Run", "time": 0.38, "name": "right" }
	]
}
```

| Part | Meaning |
| --- | --- |
| Parameter | a `name`, a `kind` (`number`, the default, or `trigger`) and a starting `value`; 16 at most |
| `root` | the joint whose travel is root motion; without it, the model's topmost skinned joint, or the joint below it when it is the only one and the clips never move the joint above |
| Layer | a `name`, a `start` state, `states` and `transitions`; layers after the first also take a `mask`, `additive`, `weight` and `weight_parameter` (below); 8 at most |
| State | a `name` and a `clip`, or `points` of a spread with its parameters `x` and `y`; `speed` (1), `speed_parameter` that multiplies it, `loop` (on) and `place`, where its box sits in the graph as `[ across, down ]` (rows of four without it); 64 a layer |
| Transition | `from` a state or `any`, `to` a state, conditions in `when`, an `exit` time, a `blend` in seconds (0.2) and `sync` |
| Condition | a `parameter`, a `test` (`above`, `below`, `at_least`, `at_most`, `equal`, `not_equal`, `set` for not zero, `unset` for zero) and a `value`; 8 a transition |
| Event | a `clip`, a `time` in seconds and a `name`, sent to game systems ([below](#animation-events)); 1024 a machine |
| Mark | a `clip`, a `time` in seconds and a `name`, where clips meet ([below](#marks)); 16 a clip |

Each state keeps a phase from 0 to 1 through its clips: on every tick it moves on by the step times the animator's `speed`, the state's `speed` and its speed parameter, over the state's length, and wraps or holds at 1. At the start of a tick each layer looks through its transitions in order and takes the first that leaves its state (a transition from `any` never goes to the state it is in) whose conditions all hold and, when it has an `exit`, whose state has reached that phase. A transition with neither conditions nor an exit is never taken. Taking it uses up the triggers its conditions name, setting them back to 0, and starts a fade of `blend` seconds from the old state, which keeps playing, to the new one, which starts at phase 0, or at the old state's phase with `sync` (between the same [marks](#marks) when both have them). A transition taken during a fade fades from the state it interrupts.

A machine that cannot be read, such as one naming a state, parameter or test it does not have, or with a blend below zero or a number that is not one, is refused with the reason, for example `a transition in layer Base goes from Idle to Gone, and the layer has no such state`, and its characters keep their last pose. A changed machine file starts its characters over in their start states.

## Sharing machines

A machine can be made from another, so a guard, a wounded guard and a tired one keep one set of states and each plays its own clips in them:

```
{
	"from": "hero.machine",
	"clips": [ { "clip": "Walk", "to": "Limp" } ],
	"events": [ { "clip": "Limp", "time": 0.7, "name": "step" } ]
}
```

It has every state, transition, layer and parameter of the machine named by `from`, playing `Limp` wherever that one plays `Walk`. Events and marks on clips that are not swapped come along; a swapped clip has those given here. Such a file has no parameters or layers of its own. It can itself be the source of others, up to eight deep.

A single layer can come from another machine too, so many characters share one way of handling a weapon:

```
{ "name": "Arms", "mask": [ "Spine" ], "weight": 1, "from": "rifle.machine" }
```

The layer plays the states and transitions of that file's first layer, under its own name, mask and weight. Parameters of the same name in both files are one, starting at the value this file gives; the others are added, within the 16 a machine takes. Events and marks of the clips the layer plays come along.

Changing the source changes everything made from it, in the running editor too, and its characters start over in their start states. A source that is missing, cannot be read or leads back to the machine itself is refused with the reason.

In the State Machine view a shared machine shows its source's graph, which is changed in the source: the first button in the bar opens it. The side lists every clip the source plays with the one played here beside it; picking another runs `machine_clip_swap`, which also carries the events and marks of the old clip over to the same share of the new one, to start from.

![A machine made from another in the State Machine view, its walk swapped for a run](../media/machine-shared.png)

## Gestures

A gesture is a move that plays once over whatever the states pose, such as a reload, an attack or a wave. It is kept in the machine's file, in sections, each a stretch of a clip:

```
"gestures": [ {
	"name": "Reload", "mask": [ "Spine" ], "blend_in": 0.1, "blend_out": 0.2, "blend": 0.1,
	"sections": [
		{ "name": "Open", "clip": "Reload", "to": 0.4, "next": "Load" },
		{ "name": "Load", "clip": "Reload", "from": 0.4, "to": 0.9, "next": "Load" },
		{ "name": "Close", "clip": "Reload", "from": 0.9 }
	]
} ]
```

| Part | Default | Meaning |
| --- | --- | --- |
| `mask`, `additive` | every joint, off | which joints it moves and whether it adds to the pose, as for a [layer](#layers-masks-and-additive-layers) |
| `blend_in`, `blend_out` | 0.15, 0.2 | seconds it takes to come in, and to go: it starts to go that long before its last section ends |
| `blend` | 0.1 | seconds from one section, or one gesture, to another; a section that carries straight on in the same clip, or repeats, is not blended |
| `root_motion` | off | the travel of its clips' root moves the character, in place of the states' root motion by as much as the gesture is in |
| Section | | a `name`, a `clip`, `from` and `to` in seconds (the whole clip without them), a `speed` (1), an [`arrive`](#arriving-at-a-target) stretch, and `next`, the section that follows: itself to repeat, none to end the gesture; 32 a gesture |

Game code plays one through a `gesture_3d` beside the `animator_3d`:

```
if ( lathe::gesture_3d* hands = world.get < lathe::gesture_3d > ( hero ) ) {

	if ( input.pressed ( RELOAD ) )
		hands->play ( "Reload" );

	if ( rounds == full )
		hands->then ( "Close" );

}
```

`play ( gesture, section )` starts it from a section, the first without one; played again while it is still going, or over another gesture, it blends from where that one was. `then ( section )` chooses what follows the section playing now, once, so a shell-by-shell reload repeats `Load` until the last shell is in. `stop ( )` ends it over `blend_out`. `is_playing ( )` holds until it starts to go, and `weight` is how far in it is. Its clips send the machine's [events](#animation-events). Everything it needs is in the component, so it is saved, rewound and replayed with the scene. A machine [made from another](#sharing-machines) has the other's gestures, with its own clips in them.

The Gestures button in the State Machine view's bar (`machine_edit path= gestures=true`) shows them one a row, each section as wide as it is long and named with what follows it. Dragging a section's right edge moves its end. The side has the picked gesture's and section's settings; Preview poses the selected character at the section's start, and while the game plays Play runs it on the character, with a line for where it is.

### Arriving at a target

A lunge, a vault or a door handle has to end at a place the clip knows nothing of. A section's `"arrive": [ 0.1, 0.5 ]` names the stretch of its clip, in seconds, in which the character is brought to where its `arrive_3d` says, and at the end of it the character stands there exactly:

```
if ( lathe::arrive_3d* to = world.get < lathe::arrive_3d > ( hero ) ) {

	to->target = enemy;
	to->gap = 0.8f;
	hands->play ( "Lunge" );

}
```

| Field | Meaning |
| --- | --- |
| `target`, `place` | the entity to arrive at and a place in its space; without a target the place is in the world. A target that moves is followed |
| `gap` | meters to stop short of it, on the level; a character already closer comes no nearer |
| `turn` | `ARRIVE_3D_FACE` turns to face the place, `ARRIVE_3D_MATCH` to the target's own direction, `ARRIVE_3D_KEEP` does not turn |
| `move`, `active` | off, it only turns, or does nothing |

Each tick takes its share of what the rest of the clip's travel will not cover, so the clip's own rhythm stays and nothing jumps. Height is reached too, for climbs. Without `root_motion` the character slides there. The view draws the stretch as a line along the section's foot, with `Steer at` and `Arrive at` in the side.

![A character at the end of its Press gesture with its hand on the button it was steered to, and its Arrive 3D in the inspector](../media/arriving.png)

The character walks up from wherever it stands, and its gesture is steered so that the hand ends on the button: `place` is where its feet belong in the button's space. The picture is `lathe --editor --project Walker.lathe --scene press.scene --view game --select Walker --act "component_show type=arrive_3d" --play-ticks 106 --shot arriving.png --size 1920x1080`.

![The gestures of a machine fifty ticks into play: Lunge in two sections, the marker a third of the way through Reach, and the line along its foot where the character is steered to its target](../media/gestures.png)

The picture is `lathe --editor --project Walker.lathe --select Walker --act "machine_edit path=project/art/walker.machine gesture=Lunge section=Reach" --view machine --play-ticks 50 --shot gestures.png --size 1920x1080`.

## Spreads

A spread lays a state's clips out over one or two parameters.

A state with more than one point blends clips by its parameters. With only `x` the points lie on a line: between two neighbors the weights go linearly from one to the other, and past either end the end point plays alone. With `x` and `y` they lie on a plane and are weighed by gradient bands: each point's weight is the least, over every other point, of one minus how far the parameters have gone from it toward that other point, clamped to 0 to 1, and the weights are scaled to add up to one. On a point its clip plays alone; in the middle of four points around it each weighs a quarter.

A point, or a state with one clip, marked `"mirror": true` plays its clip with left and right swapped, root motion included, so one strafe to the left serves both sides:

```json
{ "name": "Strafe", "x": "side", "points": [ { "clip": "Strafe Left", "x": -1 }, { "clip": "Strafe Left", "x": 1, "mirror": true } ] }
```

Joints are paired by the model's body (above) and otherwise by names that differ only in the side. The clip is mirrored across the model's own middle, so both sides may have different joint axes. A joint on one side with nothing across from it, such as a sword in the right hand, keeps its rest place there.

All the clips of a state share one phase, and the state's length is the mean of their lengths, by weight, each over its point's `speed`. So clips that start on the same foot stay in step whatever the blend: a walk of one second and a run of 0.6 seconds blended half and half both take 0.8 seconds a cycle, and both feet pass under the hips together half way through it.

## Choosing a clip

A state can hold several clips and play only one of them: a hard landing after a long fall, another when hurt, a light one otherwise. `choices` lists them in order, each with the conditions it waits for, written as on a transition:

```json
{ "name": "Land", "loop": false, "choices": [
	{ "clip": "Land Hurt", "when": [ { "parameter": "fall", "test": "above", "value": 6 }, { "parameter": "hurt", "test": "set" } ] },
	{ "clip": "Land Hard", "when": [ { "parameter": "fall", "test": "above", "value": 6 } ] },
	{ "clip": "Land Soft" }
] }
```

On entering the state the first choice whose conditions all hold is picked, and the last when none does. A trigger that led into the state still counts as set. The pick stays until the state is left, so parameters that change meanwhile never swap the clip half way through. A choice takes `speed` and `mirror` as a point does; its events, marks and root motion are those of its clip, and the state is as long as that clip. A state takes up to 16 choices and has no `clip`, `points`, `x` or `y` of its own beside them. The pick is part of the character's state: it rewinds with the world and is sent with it.

![Three characters with one state machine 45 ticks after landing: from low already standing, from high still crouched, and from high while hurt staggering on](../media/choices.png)

The picture is `lathe --editor --project Walker.lathe --scene land.scene --view game --select "High fall" --play-ticks 45 --shot choices.png --size 1920x1080`.

## Marks

Clips made at different times rarely put their feet down at the same share of their length. Marks name those moments, such as `left` and `right` for the footfalls, and the clips of a state then meet at them: whatever the blend, every clip is at its own `left` at the same time, and between two marks each moves evenly from one to the next.

- The clip with the most marks leads, the first of them when several have as many. The state's phase is that clip's.
- Another clip follows when its marks have the same names in the same order, starting anywhere round the cycle. A clip with one stride beside one with two plays twice.
- A clip with other names or none plays evenly along, as without marks.
- In a state that plays once, the clips also start and end together.
- A clip alone in the blend plays exactly at the pace it was made; blended clips take the mean of their lengths, by weight, as before.
- In a mirrored clip `left` and `right` change places, also as `l` and `r` or inside a name: `foot_l`, `LeftFoot`.

A transition with `sync` between two states with marks starts the new one between the same two marks, as far along as the old one was.

![A walk's events and marks over its keys in the Animation view: a step event as each foot lands, and a mark for each side](../media/marks.png)

## Layers, masks and additive layers

The first layer poses the whole character. Each later layer is blended over it by its `weight`, times its `weight_parameter` when it has one, from 0 to 1. A `mask` lists joints: the layer then moves only them and every joint below them, so an upper-body layer masked to the spine aims or reloads while the first layer's legs keep running. An `additive` layer adds each of its clips' change from the skeleton's rest pose, turns multiplied in and moves added, scaled by its weight, so an aim pose turns whatever the character is doing.

## Wiring poses

Where stacking the layers in their order is not enough, `poses` in a `.machine` file wires them freely: each entry makes a pose, most of them from others, and `result` names the one the character shows. The layers then only play; their weights, joints and adding are left to the graph.

```json
"result": "Leaning",
"poses": [
	{ "name": "Legs", "kind": "layer", "layer": "Base" },
	{ "name": "Arms", "kind": "layer", "layer": "Upper" },
	{ "name": "Aiming", "kind": "blend", "inputs": { "from": "Legs", "to": "Arms" }, "parameter": "aim", "mask": [ "Spine" ] },
	{ "name": "Lean", "kind": "clip", "clip": "Lean", "parameter": "lean" },
	{ "name": "Straight", "kind": "clip", "clip": "Lean", "amount": 0 },
	{ "name": "Lean change", "kind": "difference", "inputs": { "pose": "Lean", "without": "Straight" } },
	{ "name": "Leaning", "kind": "add", "inputs": { "pose": "Aiming", "added": "Lean change" } }
]
```

| Kind | Inputs | What it gives |
| --- | --- | --- |
| `layer` | | What `layer` plays, with its fades |
| `clip` | | `clip` at `amount` seconds. With a `parameter`, from 0 at the clip's start to 1 at its end; with a `layer`, as far through as that layer is through its own |
| `rest` | | The model at rest |
| `blend` | `from`, `to` | From one to the other by `amount`, on the joints in `mask` and all below them, or on all |
| `add` | `pose`, `added` | The first with `amount` of a difference on top, on the joints in `mask` or on all |
| `difference` | `pose`, `without` | What has to be added to the second to get the first |
| `among` | `first` to `fourth` | One of up to four by number, 0 the first; between two numbers it blends the two |
| `mirror` | `pose` | The same with left and right changed over |

A `blend` and an `add` go from 0 to 1, their `amount` times their `parameter` when they have one; an `among` adds the two. An input with nothing connected is the model at rest. The poses can be listed in any order, but not go around in a circle, and a machine has at most 32. Those that do not show, such as the far side of a blend at 0, are not worked out. A machine that takes its states from another takes its graph too, with its own clips swapped in, and [gestures](#gestures), [stances](#stances) and reaching are laid over what the graph gives.

![The Poses page of the walker's machine: legs and arms blended by aim, then turned to the other side by which hand it is](../media/poses.png)

Poses in the State Machine view's bar (`machine_edit path= poses=true`) shows the graph. Wire poses fills it with what the layers gave, so the character looks the same until it is changed. Dragging from the dot on the right of a box to one on the left of another connects them, and dragging it to Character shows that pose; dragging a box moves it, and dragging the empty graph moves all of it. The side edits the picked pose. While the character plays or is [rehearsed](#rehearsing-a-machine), the boxes give their amounts at that moment, and what reaches the character is lit.

The picture is `lathe --editor --project Walker.lathe --scene poses.scene --select Walker --act "view_close view=inspector" --act "view_close view=hierarchy" --act "machine_edit path=project/art/poses.machine pose=Aiming" --view machine --act "rehearse shown=on" --act "rehearse_step ticks=22" --shot poses.png --size 1920x1080`.

## Root motion

With `root_motion` on, each tick the root joint's travel through the first layer's clips, the change of its place from the time before the tick to the time after it (across the loop when the clip wrapped), weighted like the clips, is taken in the model's space, kept level, turned and sized by the entity's `rotation` and `scale`, and added to its `position`. The root is then put back over the entity's origin, keeping its height, so the pose does not run away from the entity. A one second walk that carries the hips 1.4 m forward moves its entity 2.1 m in a second and a half.

On an entity with a [`walker`](physics.md#walkers) the travel goes to the walker instead of `position`, so walls stop the character and it climbs steps, follows slopes and pushes what it meets.

![Three characters playing the same walking clip for 100 ticks: one has climbed three steps, one stands at a wall it cannot pass, and one has walked on over flat ground](../media/root-motion.png)

All three started in a row and play one clip, whose own travel moves them. The picture is `lathe --editor --project Walker.lathe --scene travel.scene --view game --play-ticks 100 --select Climbing --shot root-motion.png --size 1920x1080`.

## Reaching, aiming and looking in 3D

An `ik_3d` on an entity under a character (its child in the hierarchy) bends the character's pose after the animators have posed it, on the same tick, so hands stay on a weapon and a gun points where the player aims whatever the clips do. **Component › Reaching joint**, or `ik_create_3d id=@N joint= kind= target=@M`, adds one for the right hand, or the head for `look`, where no joint is named. Without a target it makes one where the joint is, or a meter ahead of it for `aim` and `look`, so the pose changes only once the target moves.

| Field | Default | Meaning |
| --- | --- | --- |
| `kind` | `two_bone` | `two_bone` bends a limb, the joint, its parent and its parent's parent, like a hand, forearm and upper arm; `aim` turns a chain of joints so an axis of the joint points at the target; `look` turns the joint alone; `body` reaches with the [whole body](#reaching-with-the-whole-body); `hold` keeps the joint where the clips have it while the body reaches |
| `joint` | empty | the joint's name in the model |
| `target` | none | the entity reached for: its place, plus `offset` turned and sized with it; with none, `offset` is a place in the world |
| `offset` | 0, 0, 0 | |
| `pole` | 0, 0, 0 | for `two_bone` and `body`, the way the middle joint bends, in the character's space (an elbow back is 0, 0, -1); zero keeps the bend the pose has |
| `axis` | 0, 0, 1 | for `aim` and `look`, the direction in the joint's space that should point at the target, such as a gun's barrel |
| `weight` | 1 | how much of the solution is used, 0 to 1 |
| `chain` | 1 | for `aim`, how many joints from this one up share the turn, 1 to 8 |
| `weights` | 1 each | for `aim`, each link's share of the turn, from the joint up |
| `limit` | 0 | for `aim` and `look`, the most the axis turns away from where the pose points it, in radians; 0 for no limit; for `body`, the most each joint of the trunk turns, where 0 is 0.6, and 0.4 for a shoulder |
| `order` | 0 | goals with lower orders are solved first; equal orders go by stable id |

The two-bone solver keeps both segments their lengths and finds the middle joint by the law of cosines: it lies on the side of the line from the top joint to the target that the pole points to. A target out of reach straightens the limb toward it, and one too close folds it as far as the segments allow. The end joint keeps the turn it had in the world, so a hand keeps its grip and a foot its angle.

The aim solver goes from the top of the chain down to the joint, turning each link by its share of the turn that would point the axis at the target from where the joint is now, and repeats nine times, so a gun held in the left hand with shares of 0.4, 0.2 and 0.2 for the hand, forearm and arm and 0.3 each for the upper chest and chest points within a thousandth of a radian of its target with the spine turning with it. A link with a share of 0 does not turn.

### Reaching with the whole body

A `body` goal lets the whole character help a joint reach its target. While a hand can get there with its arm alone, only the arm moves; past that the spine bends, the hips move and the knees give, with both feet staying where the clips put them.

![Four characters reaching marks near the floor, ahead, below with both hands, and overhead, with the settings of one goal in the inspector](../media/reach.png)

The picture is `lathe --editor --project Walker.lathe --scene reach.scene --select "Lifter Hand R" --view game --play-ticks 4 --shot reach.png --size 1920x1080`.

- Any number of `body` and `hold` goals on a character, up to 16 with the feet, are solved together at the place of the first one in the order, so two hands and the head can each have a target.
- The feet of the model's [body](#bodies-and-borrowed-clips) are held without being asked. A `body` goal on a foot moves it instead. For a creature whose feet are not known, add a `hold` for each.
- A `hold` on a hand keeps it on a rail or a wheel while the other hand reaches.
- A joint of the trunk, such as the head or the chest, can be a goal too.
- The hips go back as the chest goes forward, which keeps the character over its feet.
- The solution is the smallest change to the pose that reaches the targets, and it depends on nothing but the pose and the targets, so it moves smoothly as they do and comes out the same when a tick is played again. A target out of reach is leaned toward as far as the limits allow, with the feet still down.

## Feet on the ground

A `feet_3d` on a character stands its feet on the ground under them each tick, after the goals above. **Component › Feet on the ground**, or `feet_create_3d id=@N`, adds it with the feet of the model's [body](#bodies-and-borrowed-clips):

| Field | Default | Meaning |
| --- | --- | --- |
| `left`, `right` | empty | the names of the foot joints |
| `height` | 0 | how far the ankle is above the sole; 0 takes the foot's height in the rest pose |
| `above`, `reach` | 0.5, 0.6 | the ray under each foot starts this far above the ankle and ends this far below it |
| `layers` | all | the physics layers the rays hit |
| `weight` | 1 | how much of the placement is used |
| `pole` | 0, 0, 1 | the way the knees bend, in the character's space |
| `hips` | on | lowers the hips when a foot has to reach down |

Each foot casts a ray straight down in the character's space through the 3D physics world, past the character's own body. Where it hits, the ankle is to stand `height` above the hit; when either foot must go down, and `hips` is on, the root joint is lowered by the larger drop, and each leg is then bent by the two-bone solver so its ankle lands there, the foot keeping its angle. A foot whose ray hits nothing keeps its pose. On a step 0.1 up under the left foot and a hole 0.15 down under the right, the hips of a character standing at 0.95 go down to 0.8 and both ankles stand 0.06 over their ground.

## Walking without clips

A `legs_3d` on a character makes its legs walk by themselves, however the character is moved: by game code, a path, physics or a clip on its entity. It suits spiders, insects, robots and anything with an odd number of legs, and works on two legs as well. **Component › Walking legs**, or `legs_create id=@N`, adds it and finds the feet.

![A spider with no clips walking over uneven stones, each foot on the stone under it](../media/legs.png)

The picture is `lathe --editor --project Walker.lathe --scene spider.scene --view game --play-ticks 140 --select Spider --shot legs.png --size 1920x1080`.

Each foot stays exactly where it stands while the body goes on. When it is left behind it steps to where it will be needed, ahead of its place under the body by half of what the body covers while it stands, turning included. The body goes up and down and tilts with the ground its feet are on, and goes down when a leg could not reach otherwise. When the character stops, the feet come back under it.

| Field | Default | Meaning |
| --- | --- | --- |
| `feet` | empty | the names of the foot joints with commas between; empty takes the feet of the model's [body](#bodies-and-borrowed-clips), or without them the ends of the skeleton that rest on the ground |
| `groups` | 2 | how many groups of legs take turns. 2 is a trot, with each leg against its neighbors; as many as there are legs steps with one at a time |
| `stride` | 0 | how far a foot may be left behind before it steps, in meters; 0 takes 0.3 of the length of the legs |
| `lift` | 0 | how high a step goes, in meters; 0 takes 0.15 of the length of the legs |
| `time` | 0.25 | seconds a step takes; when the character is too fast for that, steps are shorter in time |
| `above`, `reach` | 0 | how far above and below a foot's place its ground is looked for, in meters; 0 takes 0.75 of the length of the legs |
| `layers` | all | the physics layers the feet stand on |
| `ride`, `tilt` | 1 | how much the body goes up and down, and tilts, with the ground. Two feet tilt nothing |
| `settle` | 0.15 | seconds the body takes to follow the feet |
| `weight` | 1 | how much of the walk is used over the clips |
| `pole` | 0, 0, 0 | the way the knees bend, in the character's space; 0 bends each as it is modeled |

A leg goes from its foot up to the joint below the one all legs share, with any number of joints between. It bends at the joint that stands out most from the line between its ends, and the rest keep their angles. Clips play on above the legs, and [goals](#reaching-aiming-and-looking-in-3d), ties and swaying joints come after them.

Each foot that lands sends an `animation_event_3d` with `lathe::event_key ( "step" )` as its `key` and the key of the foot joint's name as its `clip`, for sounds and dust. Where the feet stand is kept in `state`, so a walk rewinds with the tick.

## Stances

A stance is a pose with a name: a smile, a fist, a lean, a hurt shoulder. A character shows any part of it, from none to all, and several at once, so a few stances make many faces or hands. They are in a `.stances` file any number of characters share, and each character's `stances_3d` keeps how much of each it shows. The amounts are numbers, so the inspector sets them, clips key them and game code drives them.

| Field of `stances_3d` | Default | Meaning |
| --- | --- | --- |
| `stances` | none | the stances file |
| `weight` | 1 | how much of all of them is used: 0 leaves the pose as it was |
| `keys`, `values` | none | up to 64 stances and how much of each is shown, from 0 to 1; one not listed is not shown |

```
void game::wince ( lathe::query < lathe::stances_3d&, const health& > hurt ) {

	for ( auto [ stances, one ] : hurt )
		stances.set ( "Wince", 1.0f - one.amount );

}
```

`set` says false when 64 other stances are set already, `get` reads one back and `clear` shows none of it.

A stance keeps how far it takes joints and morph targets from rest, and only the ones it moves:

```
{
	"stances": [
		{ "name": "Fist", "way": "hold", "joints": [ { "joint": "Finger1 L", "turn": [ 0, 0, 0.64, 0.77 ] } ], "morphs": [ ] },
		{ "name": "Smile", "way": "add", "joints": [ ], "morphs": [ { "morph": "Smile", "weight": 0.8 } ] }
	]
}
```

`move` is in meters and `turn` a quaternion, both along the axes of the joint's parent, and `scale` is times its size. What is left out stays as it is at rest. The two ways a stance goes over the pose below it:

| Way | What it does |
| --- | --- |
| `add` | Moves each joint on from wherever the clip has it, as a lean over a walk |
| `hold` | Brings each joint to the stance's own pose, whatever the clip does with it, as a fist around a sword |

An add stance is measured from the model at rest unless `over` names the clip it is meant for. A model that rests with its arms out needs that for a whole body: a slump measured from rest holds the turn that brings the arms down, and would bring them down twice over a clip that already has, while one made with `over=Stand` keeps only what differs from standing.

Stances go on in the order of the file, after the clips and gestures and before the character's [rig](#rig-graphs), so a rig still keeps its feet planted. A character without an `animator_3d` is posed from its rest pose. A joint or morph target the model does not have is left out, and the inspector says which. A `morph_3d` has the last word on the targets it sets. A `.stances` file changed outside the editor is read again when it is saved.

In the inspector a Stances 3D lists the stances by name: drag or type how much is shown, and the arrow at the end shows none of it. `Add shown pose` makes a stance of the pose the character has right now, so a clip in the Animation view, a rig's grips or other stances can all be used to make one. `Edit` picks a stance to rename, to change the way it goes on, to take again or to remove. When the Animation view is recording, an amount changed there is keyed, as `stances_3d.Smile`.

![Three characters that share a stances file: one in mid stride looking aside, one cheering, and one staggering, whose amounts of each stance are listed in the inspector](../media/stances.png)

| Action | What it does |
| --- | --- |
| `stances_create path= id=@N` | Writes an empty stances file and gives a character a `stances_3d` that uses it. Giving it is one step; the file stays |
| `stance_add path= name= id=@N clip= time= over= joints= way=` | Adds a stance from the pose the character is shown in, or from a time in a clip; `joints` keeps only those and all below them, and without `id` it starts empty |
| `stance_take path= stance= id=@N clip= time= over= joints=` | Puts another pose in a stance |
| `stance_set path= stance= name= way=` | Renames a stance or changes the way it goes on; what is left out stays |
| `stance_joint_set path= stance= joint= yaw= pitch= roll= x= y= z= size=` | Sets how far it takes one joint, in degrees and meters |
| `stance_morph_set path= stance= morph= weight=` | Sets how far it takes one morph target, or takes the target out without `weight` |
| `stance_remove path= stance=` | Removes a stance |
| `stance_weigh id=@N name= value=` | Sets how much of a stance one character shows, or none of it without `value` |

## Rig graphs

A rig graph works out joints from a few named controls: a crouch that keeps both feet planted, a lean that keeps the eyes level, a tail that waves by itself. It is a `.rig` file any number of characters share, and each character's `rig_3d` keeps its own values for the controls. The controls are numbers, so the inspector sets them, clips key them and game code drives them.

| Field of `rig_3d` | Default | Meaning |
| --- | --- | --- |
| `rig` | none | the rig file |
| `weight` | 1 | how much of the rig is used: 0 leaves the pose as it was |
| `keys`, `values` | none | up to 64 controls and their values; one not listed stays at what the rig starts it with |

```
void game::crouch ( lathe::query < lathe::rig_3d&, const mood& > crowd ) {

	for ( auto [ rig, one ] : crowd )
		rig.set ( "crouch", one.fear );

}
```

`set` says false when 64 other controls are set already, `get` reads one back and `clear` hands it back to the rig. A value outside a control's range is used as the nearest end of it.

A rig is a list of nodes that run from first to last. Each has a name, a kind and inputs, and an input takes a number, three or four numbers, a control, or a node before it. `foot.y` takes one number of a node, and `foot.turn` how a joint is turned:

```
{
	"controls": [ { "name": "crouch", "value": 0, "least": 0, "most": 1 } ],
	"nodes": [
		{ "name": "left", "kind": "joint", "joint": "Foot L" },
		{ "name": "depth", "kind": "multiply", "a": "crouch", "b": -0.42 },
		{ "name": "down", "kind": "combine", "y": "depth" },
		{ "name": "hips", "kind": "move", "joint": "Hips", "by": "down" },
		{ "name": "plant left", "kind": "reach", "joint": "Foot L", "at": "left", "pole": [ 0.1, 0.5, 2 ] },
		{ "name": "flat left", "kind": "face", "joint": "Foot L", "turn": "left.turn" }
	]
}
```

The first node reads where the clip put the foot, before the hips go down and take it along; the last two put it back there. That is why the order matters. Places are in meters and turns in the character's space.

| Kind | What it does | Inputs |
| --- | --- | --- |
| `joint` | Reads where a joint is and how it is turned | |
| `time` | The seconds the game has played | |
| `add`, `subtract`, `multiply` | One value and another | `a`, `b` |
| `mix` | Goes from one value to another by an amount | `a`, `b`, `amount` |
| `limit` | Keeps a value between two others | `value`, `least`, `most` |
| `remap` | Moves a value from one range to another, kept inside it | `value`, `from`, `to`, `into`, `onto` |
| `sine` | A wave between -1 and 1 that repeats each time its value grows by 1 | `value` |
| `length` | How long a vector is | `value` |
| `combine` | A vector from three numbers | `x`, `y`, `z` |
| `angle` | A turn about an axis | `axis`, `degrees` |
| `turn_by` | One turn after another | `a`, `b` |
| `turned` | A vector turned by a turn | `value`, `by` |
| `move` | Moves a joint | `by`, `weight` |
| `turn` | Turns a joint further, about its own axes | `by`, `weight` |
| `place` | Puts a joint somewhere | `at`, `weight` |
| `face` | Gives a joint a turn | `turn`, `weight` |
| `reach` | Bends the two joints above a joint so that it gets to a place | `at`, `pole`, `weight` |
| `point` | Turns a joint so that an axis of it points at a place | `at`, `axis`, `up`, `weight` |
| `follow` | Takes a joint along with its `source`, as they are in the rest pose | `offset`, `weight` |

On each tick rigs run after the clips and gestures and before the feet, goals, ties and sway, which therefore see what the rig did. A character without an `animator_3d` is posed from its rest pose. A rig can have 64 controls and 256 nodes. A node whose joint the model does not have does nothing, and the rest of the rig goes on working. A `.rig` file changed outside the editor is read again when it is saved.

### The Rig view

The Rig view (`view_show view=rig`, or `rig_edit path=`) shows the selected character's rig, or the one last opened. The controls are on the left and each node is a box with its inputs down its left side. Dragging from the dot on the right of a box or control to a dot on the left of another connects them; dropping it on an input of an earlier node moves the one it reads ahead, with all that one needs itself, and a loop is refused. Dragging a box moves it on a 10 pixel grid and dragging the empty graph moves it all. The bar adds nodes and controls. The side lists what is selected: a control's name, value and range, or a node's name, joint and what each input takes, where a number, a name or `none` can be typed.

![The Rig view with a crouch: two controls on the left wired through the nodes that lower the hips, bend the spine and keep both feet planted, and the picked node's inputs and the rig's grips at the side](../media/rig.png)

The picture is `lathe --editor --project Walker.lathe --scene crouch.scene --view rig --select Sneaking --act "rig_edit path=project/art/crouch.rig node=\"plant left\" grip=hips" --shot rig.png --size 1920x1080`.

While the game is stopped a character with a rig is drawn as the rig poses it, over the clip the Animation view shows when it is showing that character's, and at rest otherwise. In the inspector its Rig 3D lists the controls by name: drag or type a value, and the arrow at the end hands it back to the rig. When the Animation view is recording, a control changed there is keyed, as `rig_3d.crouch`.

### Dragging controls in the scene view

A grip is a small square on one of the character's joints that sets controls when it is dragged. The selected character's grips show in the scene view while the game is stopped. A rig keeps them beside its nodes:

```
"grips": [ { "name": "hips", "joint": "Hips", "y": "crouch", "travel": [ 1, -0.42, 1 ], "offset": [ 0, 0, 0 ] } ]
```

`x`, `y` and `z` name the control that dragging along each of the character's axes sets, and `travel` is how many meters take it from its least to its most, below 0 the other way. Here pulling the hips 0.42 m down takes `crouch` from 0 to 1, and the grip stays under the pointer because the rig lowers the hips by as much. A grip with one axis moves along it and one with two in their plane. `offset` moves the square off the joint, in meters along the character's axes.

A drag is one undo step. While the Animation view is recording it keys the controls it moved instead, so a character is posed and keyed by its hips, hands and head without touching a number. The Rig view lists the grips at the side, where each one's joint, controls, travel and offset can be changed. A rig can have 64.

![Three characters with the same rig: standing, half crouched, and crouched and leaning with both feet planted, with the grips on that one's hips and chest](../media/grips.png)

The picture is `lathe --editor --project Walker.lathe --scene crouch.scene --select Ground --act "rig_set id=@5 name=crouch value=0.6" --act "rig_set id=@6 name=crouch value=1" --act "rig_set id=@6 name=lean value=35" --act view_frame --act "selection_set ids=@6" --shot grips.png --size 1920x1080`.

### Rig actions

Every change is one undo step, and undoing writes the file back byte for byte:

| Action | What it does |
| --- | --- |
| `rig_create_3d path= id=@N` | Writes an empty rig file and gives a character a `rig_3d` that uses it. Giving it is one step; the file stays |
| `rig_control_add path= name= value= least= most=` | Adds a control |
| `rig_control_set path= control= name= value= least= most=` | Renames a control or changes its start and range; what is left out stays |
| `rig_control_remove path= control=` | Removes a control; inputs that read it go back to what they start with |
| `rig_node_add path= kind= name= joint= source= x= y=` | Adds a node at the end |
| `rig_node_set path= node= name= joint= source= input= value= x= y=` | Renames or moves a node, gives it another joint, or sets one of its inputs; what is left out stays |
| `rig_node_remove path= node=` | Removes a node; inputs that read it go back to what they start with |
| `rig_grip_add path= name= joint= x= y= z= travel= offset=` | Puts a grip on a joint |
| `rig_grip_set path= grip= name= joint= x= y= z= travel= offset=` | Changes a grip; `x=none` takes the control off an axis, what is left out stays |
| `rig_grip_remove path= grip=` | Removes a grip; the controls it set stay |
| `rig_set id=@N name= value=` | Sets a control of one character, or hands it back to the rig without `value` |

## Roving

`rove_3d` plays a character's walks, runs, starts and turns by looking for the place in a list of clips that best fits how the character stands now and where it is asked to go. There are no states or transitions to draw: the game says how fast to go and which way, and more clips give it more to choose from.

| Field of `rove_3d` | Default | Meaning |
| --- | --- | --- |
| `rove` | none | the rove file that lists the clips |
| `wanted` | 0 0 0 | where to go, in meters a second in the world; `y` is not used |
| `waited` | 0 | the seconds since the last search |
| `cost` | 0 | how far the place it plays was from what was asked for, at the last search |

```
void game::steer ( lathe::query < lathe::rove_3d&, const intent& > walkers ) {

	for ( auto [ rove, one ] : walkers )
		rove.wanted = one.direction * one.speed;

}
```

The character needs a `skeleton_3d` and an `animator_3d` without a machine. Roving sets that animator's `clip`, `next` and times, so fades, events, root motion and rewinding work as they do for a clip played by hand. With `root_motion` on, the clips move the character. The game turns it: `rotation` decides what is forward, and a clip's own turning is not used.

The list is a `.rove` file:

```
{
	"every": 0.1,
	"fade": 0.25,
	"response": 0.1,
	"keep": 0.15,
	"travel": 1,
	"pose": 0.35,
	"joints": [ "Foot L", "Foot R" ],
	"clips": [
		{ "clip": "Idle" },
		{ "clip": "Walk" },
		{ "clip": "Stop", "loop": false, "bias": 0.05 },
		{ "clip": "Jog in place", "going": [ 0, 2.6 ] }
	]
}
```

| Setting | Meaning |
| --- | --- |
| `every` | Seconds between searches |
| `fade` | Seconds it takes to go over to a new place |
| `response` | How soon the character is expected to go as asked: with 0.1 it is 63% of the way there after a tenth of a second. Longer suits a list with clips that start and stop |
| `keep` | How much closer another place has to be before it is taken, as a share: 0.15 is 15% |
| `travel`, `pose` | How much going where it is asked counts, and how much looking like it does now |
| `joints` | Up to 8 joints whose places and speeds are compared; both feet when left out |
| `loop` | Off for a clip that plays once. It is left before its end, and not entered where less than a fade would be left to play |
| `bias` | Added to the cost of a clip, so that it is taken only when it fits better by that much |
| `going` | Meters a second sideways and forward, for a clip that stays on the spot |

When the file is first used every clip is measured 30 times a second: where the hips will have gone after 0.2, 0.4 and 0.7 seconds, how fast they go, and where each joint is and how fast it moves. Each measure is divided by how much it varies over all the clips, so meters and meters a second weigh the same. A search compares those with the place playing now and the path that is asked for. Measures are kept in blocks of 16 with their least and most, and a block that cannot hold anything closer is passed over whole. The search always finds what comparing every one would.

A rove file can list 256 clips. It is read again when it is saved, and when the model or its clips change.

### The Rove view

The Rove view (`view_show view=rove`, or `rove_edit path=`) shows what the selected character can choose from. The plot looks down on the character, which stands in the middle and faces up. Every dot is one pose of a clip, drawn where it will have gone after 0.7 seconds, and the rings are whole meters a second. A gap between the dots is a speed or a direction no clip has.

Drag the white square to try a speed. The white line is the path that is asked for and the colored one is where the pose the search picks will go; the side names that pose, its cost and how many poses had to be compared. Click a dot to search from that pose, or empty space to search from any. While the game runs the view shows what the character is asked for, what it plays and what it would go to.

![The Rove view: rings of whole meters a second with a dot for each clip, a speed of 2.8 forward and 0.6 to the right tried with the white square, and the run it goes to in blue](../media/rove.png)

The picture is `lathe --editor --project Walker.lathe --scene rove.scene --select Runner --act "rove_edit path=project/art/braid.rove clip=Walk sideways=0.6 forward=2.8" --view rove --shot rove.png --size 1920x1080`.

The bar adds one of the model's other clips. The side lists the clips, how the selected one is used, and the settings.

Every change is one undo step, and undoing writes the file back byte for byte:

| Action | What it does |
| --- | --- |
| `rove_create path= id=@N` | Writes a rove file that lists the clips of the character's model that move its hips, and gives it a `rove_3d` that uses it. Giving it is one step; the file stays |
| `rove_set path= every= fade= response= keep= travel= pose= joints=` | Changes the settings; what is left out stays. `joints=none` compares both feet |
| `rove_clip_add path= clip= loop= bias= sideways= forward=` | Adds a clip |
| `rove_clip_set path= clip= loop= bias= sideways= forward=` | Changes how a clip is used; what is left out stays |
| `rove_clip_remove path= clip=` | Takes a clip out |
| `rove_edit path= clip= sideways= forward=` | Shows the file in the view, with a clip selected and a speed tried |

## Tying joints

A `tie_3d` on an entity under a character ties one of its joints to another joint or to an entity, on each tick, after the goals and the feet and before anything sways. A character can have any number, and a later tie sees what the earlier ones did.

![A figure whose hips follow a tilted board while its head stays upright, between two figures whose arms point at a red ball](../media/ties.png)

| Kind | What the joint does |
| --- | --- |
| `follow` | goes along with its source: a holster with the hips, a second hand with a rifle, a rider's hips with a saddle |
| `point` | turns so that `axis` points at its source: eyes at a ball, a turret at a car |
| `twist` | takes a share of how far its source is twisted about `axis` from the rest pose: a forearm's twist joint takes half of the hand's, so the skin does not pinch at the wrist |

| Field | Default | Meaning |
| --- | --- | --- |
| `kind` | follow | what the tie does |
| `order` | 0 | lower orders are tied first; equal orders go by stable id |
| `joint` | empty | the joint that is tied |
| `source` | empty | the joint it is tied to: this character's own, or the target's when that is another character |
| `target` | none | the entity it is tied to; with a `source` as well, that joint of it. A twist uses none |
| `offset` | 0, 0, 0 | how far from the source, in the source's own directions and scale |
| `turned` | 0, 0, 0 | how far it is turned from where the tie would put it: yaw, pitch and roll in degrees |
| `across` | 1, 1, 1 | for follow, how much of the source's place it takes along the character's x, y and z |
| `turn` | 1 | how much of the turn it takes; below 0 a twist goes the other way, which leaves an upper arm's skin behind at the shoulder |
| `axis` | 0, 0, 1 | for point and twist, a direction in the joint's space |
| `up` | 0, 1, 0 | for point, the direction in the joint's space kept as upright as it can be; 0, 0, 0 leaves its roll alone |
| `weight` | 1 | how much of the tie is used, 0 to 1 |
| `keep` | on | for follow, keeps the place the joint has beside a joint of its own character in the rest pose; off puts it on the source |

Ties are worked out by `order` over all characters together, so give a tie to another character's joint a higher order than the ties that move that joint. A tie whose joint, source or target is missing does nothing.

`tie_create id=@N joint= source= target=@M kind=` adds one under a character, also as Component, Tied joint.

## Swaying hair, tails and cloth strips

A `sway_3d` on an entity under a character makes a joint, and every joint below it, lag behind the character's movement, swing past and settle again, so hair, tails, straps and strips of cloth need no keys. A character can have any number.

![A figure half a second into a run, its braid and tail swinging behind it, and the braid's settings in the inspector](../media/sway.png)

The picture is `lathe --editor --project Walker.lathe --scene sway.scene --select "Sway Braid 1" --view game --play-ticks 32 --shot sway.png --size 1920x1080`.

| Field | Default | Meaning |
| --- | --- | --- |
| `joint` | empty | the topmost joint that sways |
| `pull` | 3 | how fast it swings about its animated pose, in swings a second; lower is looser |
| `damping` | 0.5 | how soon the swinging dies away; at 1 it returns without swinging past |
| `air` | 0.1 | how much of the damping comes from the air and not from the body, 0 to 1; more makes hair stream out behind a steady run |
| `gravity` | 0 | how much of the earth's pull it feels on top of the animated pose; 1 is all of it |
| `limit` | 1 | the most a joint turns away from its animated pose, in radians |
| `weight` | 1 | how much of the sway is used, 0 to 1 |
| `order` | 0 | lower orders are worked out first; equal orders go by stable id |
| `clear` | on | keeps the swaying joints out of the character's [hit capsules](#hit-boxes) |
| `state` | empty | where each joint's end is and how fast it moves, kept by the engine |

On each tick, after the goals and the feet, every swaying joint's end is drawn back to where the animated pose puts it by a damped spring, solved so that it stays steady at any step and stiffness, then kept at the bone's length, within the limit and out of the capsules. The ends live in the world and not in the character, so running, turning and jumping all move them; a character moved more than 2 m past its joint's length in one tick takes them along instead. In a networked game each computer sways the characters it draws by itself, and another player, drawn a little behind, trails as much there as on the tick. The state is saved, undone, rewound and replayed with the scene.

`sway_create id=@N joint=` adds one under a character, also as Component, Swaying joint.

## Stepped animation

A `stepped_3d` beside a `model_3d` draws it in poses that are held and then jump, as hand-drawn film does, instead of moving on every frame:

| Field | Default | Meaning |
| --- | --- | --- |
| `rate` | 12 | new poses a second: 12 is on twos of a 24 frame film, 8 on threes; 0 moves smoothly |
| `start` | 0 | seconds that set this one's steps apart from the others', so a crowd does not jump together |
| `held` | empty | the pose drawn now, kept with the scene |
| `materials` | empty | the model's materials to hold, by name with `;` between them, such as `Hair; Long Coat`; empty holds the whole model |

![Three runners at the same moment of the same run: one drawn smoothly, one held on eight poses a second, and one whose orange braid and tail alone are held while the body runs on](../media/step.png)

With `materials` the surfaces that use them are drawn in the held pose and all others in the moving one, so hair or a coat can jump on threes while the face and body stay smooth. A name the model does not have holds nothing. A material that is held should cover a whole piece of the character: where it meets a moving surface the two part by as much as the pose moved since the last step. A clip that travels should play with `root_motion` on, so the travel goes to the entity and not into the pose; without it the held part stays behind by that distance.

Only the drawing steps. The character's own pose goes on moving on every tick under it, with its goals, its feet and its swaying joints, so shots, hit boxes and events are as exact as before, and nothing is blended between two poses. A model without a skeleton, playing an `animation_3d`, draws its clip at whole steps of the rate.

## Hit boxes

Every joint a skinned mesh leans on has a hit capsule, made when the model is loaded: from the joint to its first child when that bone is at least 8 cm long, otherwise around the joint's points, wide enough to hold every point that leans on the joint by half or more. Capsules follow the pose kept in the scene, so they are where the character was at the tick of the world they are read from; a world restored from a snapshot of an earlier tick gives that tick's capsules, which is how a server rewinds a shot.

| Function (`src/play/hitting`) | Does |
| --- | --- |
| `hitting_boxes ( world, entity, capsules )` | The character's hit capsules in the world: each with its joint, its two ends and its radius |
| `hitting_ray ( world, from, direction, reach, who, hit )` | Casts a ray through every character's capsules and gives the nearest hit: the character, the joint, the distance, the point and the normal |
| `hitboxes_ray ( capsules, from, direction, reach, hit )` (`src/animation/skeletal/hitboxes`) | The same against a list of capsules kept from any tick |

## Ragdolls and hit reactions

A `ragdoll_3d` on a character lets physics take its pose:

| Field | Default | Meaning |
| --- | --- | --- |
| `active` | off | on hands the pose to physics, from the pose the character has on that tick; off gives it back |
| `ragdolled` | off | whether physics has the pose now; written by the engine |
| `recover`, `faded` | 0.5, 0.5 | seconds the pose takes to blend back from the ragdoll to the animators, and how far it has gone |
| `mass` | 70 | kilograms shared by the bodies of a ragdoll made from the skeleton |
| `layer` | 31 | the physics layer of the ragdoll's bodies, which never collide with each other |
| `react`, `stiffness`, `damping` | 5, 80, 12 | how hard hits turn the bones of a character that is not ragdolled, and how they spring back |
| `description` | empty | a ragdoll file in the game's folder, below; empty makes one from the skeleton |
| `muscle`, `carry` | 0, 0 | how strongly it keeps to the animation while physics has it; see [muscles](#muscles) |
| `state`, `back`, `reaction` | empty | the bodies, the last ragdoll pose and the moving bones; written by the engine |

A ragdoll made from the skeleton has a capsule body for every hit capsule at least 8 cm long, as heavy as its share of `mass` by volume, and none reaching lower than the soles of the model at rest, joined to the nearest body above it by a ball joint that keeps the bone within a cone of 1.2 radians around where it points at rest, and twists no more than that. The cones are part of the physics, so a falling body leans on its own limits. A description file lists the parts instead, in JSON: each with its `joint`, its capsule's ends `a` and `b` in the joint's space, its `radius` and `mass`, its `kind` (`ball`, or `hinge` about `axis` between `lower` and `upper` radians), the `swing` a ball joint allows, and how strong its `muscle` is next to the others, 1 when left out. A part naming a joint the model does not have, a mass that is not above zero, or a lower limit over the upper, is refused. The file is read when a character first needs it and kept; while the editor is open, a change saved from outside is read again.

While a character is ragdolled, each tick after the animators and the goals above, every ragdoll's bodies go into one physics world with the scene's colliders, the character's own collider left out, and are stepped by the tick; each body's joint then sets its joint's place and turn in the pose, the joints between bodies keep their animated turns. Turning `active` off keeps the last ragdoll pose and blends from it back to what the animators pose over `recover` seconds. A character shot in the chest while walking, ragdolled and left for 600 ticks ends in the same bits on Windows and Linux, in debug and release.

### Muscles

With `muscle` and `carry` above 0 a ragdoll is not limp: physics still has its bodies, so it is pushed, blocked and shot like one, but it keeps trying to do what the animators pose.

| Field | Default | Meaning |
| --- | --- | --- |
| `muscle` | 0 | how strongly each joint turns toward its animated turn: 1 holds the pose as animated, 0.2 is about the least that holds limbs up, and below that they sag and droop until 0 leaves them limp. A joint's strength grows with the weight and length of what hangs from it, so one number suits a whole body |
| `carry` | 0 | how strongly the hips are held where the animation has them: 1 stands and walks with its clip, about 0.2 is the least that keeps it off the ground, 0 leaves it to fall over |

A part of a ragdoll file has a `muscle` of its own, times the component's, so 0 on an upper arm makes that arm hang; it is **Muscle** in the Ragdoll view and `muscle=` of `ragdoll_part_set`. A game drops both over a second for a character that is killed, or keeps them at 0.6 for one that staggers under hits and stands up straight again. A limb grips what it touches only as far as its muscles do not carry it, so a foot knocked aside slides back under the body, and a limp one drags. Muscles only turn bodies against each other, so they add no push or spin to the character as a whole. `carry` does push, as strings on a puppet would: limbs whose muscles are too weak hang from the hips by their weight. Feet that meet the ground higher than the clip has it lift the hips, instead of the hips pressing the legs into a crouch. A pose outside the cones is followed up to their edge.

![Four ragdolls five seconds into play: the limp one hanging from its hips, the weak one sagging at the knees with its arms half up, the strong one standing in its aiming pose, and one striding along with its clip](../media/muscles.png)

All four have `carry` 1, and the first three differ only in `muscle`: 0, 0.2 and 1. The picture is `lathe --editor --project Walker.lathe --scene muscles.scene --view game --play-ticks 300 --select Weak --shot muscles.png --size 1920x1080`.

### Hits

An `hit_3d` event (`who`, `point` and `impulse`, both in the world) hits a character. A ragdolled character's nearest body takes the impulse at the point. Any other character with a `ragdoll_3d` reacts: the bone whose capsule is nearest the point, its parent and its parent's parent each start turning by the turn the impulse would give about them, times `react`, a half and a quarter, and each turn springs back with `stiffness` and `damping` until it is gone, on top of whatever the animators do. A game system sends hits like any event, from any phase, and each lands once, in the next tick phase that runs. Here `shot_landed` is an event of the game that a `before_tick` system tells, and the hits land one tick later:

```
[[lathe::system ( tick )]]
void shots_hit ( lathe::events < shot_landed > shots, lathe::emit < lathe::hit_3d > hits );

void game::shots_hit ( lathe::events < shot_landed > shots, lathe::emit < lathe::hit_3d > hits ) {

	for ( const shot_landed& one : shots ) {

		lathe::hit_3d hit;

		hit.who = one.victim;
		hit.point = one.point;
		hit.impulse = { one.direction.x * 4.0f, one.direction.y * 4.0f, one.direction.z * 4.0f };
		hits ( hit );

	}

}
```

### Fitting a ragdoll

![A character's ragdoll over it in the scene view: the left upper arm is picked and shows its two ends, its radius and the cone its joint allows, and the Animation view lists the parts beside the values of the picked one](../media/ragdoll-fit.png)

**Ragdoll** in the Animation view shows the parts of the selected character's ragdoll file, and the scene view draws each part's capsule over the character. A character without a file has **Create ragdoll** there. The scene view also draws the capsules of any selected character with a `ragdoll_3d` while the view shows something else.

- Pick a part in the list or by clicking it in the scene view. It is drawn in orange, and what its joint allows in blue: a cone around the part for a ball joint, an arc from the lower to the upper angle for a hinge.
- Drag the squares at the two ends of the picked capsule to move them, and the one at its side to change its radius. The drawing follows, and letting go is one step to undo.
- The fields beside the list hold the same values and the mass, in kilograms, the strength of its muscle, the kind of joint and its limits, in degrees. A ball joint has one limit, how far it swings; a hinge has an axis and two angles.
- **Fit to skin** sizes the picked capsule to the skin its joint moves and keeps its mass and joint. **Remove part** takes it out, and the parts that hung from it hang from the next one above. **Add a part for** gives another joint one.
- **Frame** in the scene view turns about the picked part.
- While **Both sides** is on, each of these changes the part on the other side of the body as well, mirrored across the middle of the model as its [body](#bodies-and-borrowed-clips) pairs the joints.

The `mass` in the file is the sum of its parts' masses after every change. The limits are measured from the pose the model rests in.

| Action | What it does |
| --- | --- |
| `ragdoll_part_set id=@N joint= a= b= radius= mass= muscle= kind= swing= axis= lower= upper= mirror=` | Changes one part; what is left out is kept. `a`, `b` and `axis` are three numbers in the joint's space, angles are in degrees |
| `ragdoll_part_add id=@N joint= mirror=` | Gives a joint a part fitted to its skin |
| `ragdoll_part_remove id=@N joint= mirror=` | Takes a part out; one stays |
| `ragdoll_fit id=@N joint= mirror=` | Fits one part, or all of them without `joint`, to the skin |
| `ragdoll_read id=@N` | Gives the file's path, the mass and every part with the part it hangs from, as JSON |
| `ragdoll_edit shown= id=@N joint=` | Shows the ragdoll in the Animation view, or its keys again with `shown=false`, and picks a joint's part |

## Poses on every machine

A pose never depends on the poses before it. A tick first moves an animator's state on: the times, the states, the fades. Then it works the pose out from that state, the machine's parameters, where the character stands and the scene around it, in the same bits on every system. So a server sends the state and no bones, and every machine that has the state has the pose, with its layers, spreads, reaching hands and planted feet:

| Function | Does |
| --- | --- |
| `characters_state_write ( world, entity, writer )` (`src/play/characters`) | Packs an animator's state: for a machine, each layer's state, the clip it chose and its place in it, any fade under way, and the parameters that are not at the value the file gives them; for a plain animator its clips by number, times and fade; and the gesture being played, its section, time and weight, what comes next and the gesture it is taking over from |
| `characters_state_read ( world, entity, reader )` | Puts a packed state on the same character in another world. One cut short, naming a state or clip that is not there, or holding a number out of range is refused, and the character is left as it was |
| `animating_repose ( world )` (`src/play/animating`) | Works out every 3D character's pose from the state in the world without moving time on |

A machine of two layers and three parameters, in the middle of a fade, packs into 32 bytes; the pose of its 61 joints takes 2,440. Both sides need the same model, the same machine file and the entity's transform, and the entities that goals point at and feet stand on. A machine that missed updates is right again with the next one it gets. Hit capsules are read from the tick's pose and never from the smoothed one a frame draws, so every machine tests a shot against the same shape.

A character without a gesture spends one bit saying so. In an online game a gesture is sent when it starts, changes course or ends, and each machine moves it on by itself in between. A gesture the game's code asks for on the server shows on every player's machine.

Joints that sway are not sent. Each machine swings its own, so hair and tails may hang a little differently from one screen to the next.

A ragdoll's pose is worked out again from its bodies in the same way, but the bodies themselves come from physics and are not in the packed state: a character that must fall the same on every machine is simulated on each, or its `ragdoll_3d` is sent.

## Crowds and budgets

A `pace_3d` on a character lets it be posed less often the farther it is from the nearest camera, for crowds and big levels. Its clips, machine, events and root motion still go on every tick, so it is always where it should be; only the work of bending its joints is spread out, with everything that bends them after the clips: stances, rig graphs, gestures, legs, goals, ties and swaying joints. Between two poses it is drawn on the way from one to the next, so it moves smoothly and a few ticks late.

| Field | Default | Meaning |
| --- | --- | --- |
| `near` | 10 | up to this far from a camera it is posed on every tick, in meters |
| `far` | 50 | from this far on it waits as long as it may |
| `slowest` | 8 | the most ticks from one pose to the next, up to 64 |

The other fields say how it is doing: `every` is how many ticks it waits now, `since` how many have passed since its last pose. Characters take turns, so a crowd does not pose all at once. A character that is limp, getting up or flinching is posed on every tick, and with no camera in the world so is everyone.

**Posed joints** on the Project page of the Settings view, or `project_set field=posed_joints value=3000`, caps the joints posed in a tick, over all characters; 0 is no limit. The game starts with it as `joints` in the `pace_budget` resource, which a system can change as it plays. When they would be more, the farthest characters with a `pace_3d` wait twice as long, then the next farthest, and so on around until it fits or all wait as long as they may.

![A street of 126 walkers a second into play; the selected one, 56 m from the camera, is posed on every eighth tick](../media/street.png)

The picture is `lathe --editor --project Walker.lathe --scene street.scene --view game --play-ticks 60 --select "Walker 120" --shot street.png --size 1920x1080`.

Sixteen characters of 61 joints near a camera with a budget of 366 pose 366 joints a tick instead of 976, the nearest on every second tick and the farthest on every fourth. Hits against a character are tested against its newest pose.

Where a camera is differs from one player's machine to another's, so on each machine the far characters may be a few ticks apart in their poses. Where they are and what they do is not.

## Animation events

A machine's events fire when the strongest clip of a layer's state passes them while playing forward: the times from before the tick up to, not including, the time after it, and on both sides of the end when the clip loops, so an event at 0 is heard on a state's first tick. Each sends an `animation_event_3d`: `who`, the animator's entity; `clip`, the key of the clip's name; `key`, the key of the event's name (`lathe::event_key ( "step" )`); and `time`, where it sits in the clip. A mirrored clip sends its events with `left` and `right` in their names changed over, so `step_left` arrives as `step_right`.

## Characters in the editor

These actions set a 3D character up; each runs from the Component menu, the console and the MCP server like every other action:

| Action | What it does |
| --- | --- |
| `character_create id=@N machine= clip=` | Gives an entity with a skinned model a `skeleton_3d` and an `animator_3d`, driven by a machine or playing a clip. One step |
| `character_value_set id=@N name= value=` | Starts a parameter of the character's machine at a value of its own, or at the machine's again without `value`. One step |
| `ragdoll_create id=@N path= mass=` | Plans a ragdoll from the skeleton as above and writes it as a ragdoll file, beside the model as `hero.ragdoll` unless a path is given, then names it in the character's `ragdoll_3d.description`. Naming it is one step; the file stays |
| `morph_set id=@N name= value=` | Sets a morph target's weight over the clips, or hands it back to them without `value`. One step |
| `flesh_make id=@N poses= shapes=` | Works out how the character's skin bulges and creases at its joints and writes it beside the model as a [`.flesh` file](#flesh). One step |
| `flesh_remove id=@N` | Deletes that file. One step |
| `flesh_read id=@N` | Gives each joint's points, shapes, farthest move and the error left, as JSON |
| `ik_create_3d id=@N joint= kind= target=@M` | Adds an entity under the character with an `ik_3d` for the joint, `two_bone`, `aim`, `look`, `body` or `hold`, and a target when none is given. One step |
| `feet_create_3d id=@N left= right=` | Gives the character a `feet_3d` on the named feet or its body's. One step |
| `legs_create id=@N feet=` | Gives the character a `legs_3d`, so its legs walk without clips, on the named feet or the ones it finds. One step |
| `tie_create id=@N joint= source= target=@M kind=` | Adds an entity under the character with a `tie_3d` for the joint, `follow`, `point` or `twist`. One step |
| `sway_create id=@N joint=` | Adds an entity under the character with a `sway_3d` for the joint. One step |
| `machine_create path= id=@N from=` | Writes a state machine with one layer and a state for each of the character's clips, in rows of four, or one made from another machine with `from`, and points its `animator_3d` at it. Pointing at it is one step; the file stays |
| `animation_edit_3d id=@N clip= state= time= playing=` | Shows the character's clips in the Animation view at a clip or a state of its machine's first layer, a time, playing or paused |
| `animation_preview_3d id=@N clip= state= time= layer= x= y= playing=` | Poses the character as a clip or a state has it at a time while the game is stopped, or at rest with neither; `x` and `y` pick a place in the state's spread, and a state of a later layer is shown over the first layer's start state. It is not a step |

The inspector lists the parameters of the character's machine under its `animator_3d`, one row each by name. A number typed or dragged there starts that character at a value of its own; its name is then bright, and the arrow beside it goes back to the machine's value. During play the rows show the values as they are.

Selecting a character in the scene view draws its skeleton over the model: a line from each skinned joint to its parent, in the accent color, posed as the character is. The box around the skeleton, 10 cm wider on each side, is what a click picks and what Frame shows.

When the selection is an animated character and no 2D clip is open, the Animation view shows its 3D clips: a ruler in seconds, a row for each joint the clip moves with a mark at each of its keys, and the playhead. For a state, each of its clips is a row, named with the share its spread gives it at the parameters' starting values, and its keys sit where they play in the state. The bar picks a clip or a state, plays it in place and puts the character back at rest. Clicking a row moves the playhead, and dragging along the ruler, or along a state's rows, poses the character in the scene view as it goes; letting go runs `animation_edit_3d` with the time. A clip's keys are [edited in place](#in-the-animation-view).

A clip of a character with a state machine has two rows more at the top, Events and Marks, which stay in place while the joints scroll. Double-clicking a row adds one there, on hundredths of a second; clicking one picks it and dragging moves it. The bar then shows its name and its time to type, and Remove. Events and marks belong to the machine, so every character that uses it shares them, and each change is one undo step.

## The State Machine view

The State Machine view (`view_show view=machine`, or `machine_edit path= layer=`) shows a machine one layer at a time, the selected character's own when it has one. Each state is a box naming its clips, the one the layer starts in marked with a bar on its left; From anywhere, on the left, stands for every state, and each transition is an arrow. Dragging a box moves it on a 10 pixel grid; Shift+dragging from a box, or dragging from the From anywhere box, to another box adds a transition; clicking an arrow selects it; dragging the empty graph moves it. The side lists the parameters, whose starting values can be typed, and the selected state (its name, clips and speed, Start here, Preview on the selected character, Remove) or transition (its conditions, blend and exit, Keep in step, Remove). The bar picks the layer and adds states, parameters and layers.

Spread clips on a selected state (`machine_edit path= state= spread=true`) shows where its clips sit instead. Over one parameter the plot draws each clip's share from 0 to 100% along it; over two it is a plane, with a line from the value being tried to each clip that plays there, thicker for a larger share. Dragging a clip moves it, snapped to a tenth of a grid line, and a clip dragged past its neighbor changes places with it. Dragging anywhere else tries a value: the shares follow it, and the selected character is posed there, or keeps playing when Play is on. Where the plot is too narrow to name every clip beside its dot, the list on the side still does. The side picks the parameters and lists the clips with their shares; the selected clip's place, speed and clip can be typed or picked, the clip mirrored or removed.

![A state's six clips spread over sideways and forward speed, the walk playing alone where the parameters stand](../media/spread.png)

The picture is `lathe --editor --project Walker.lathe --select Walker --act "machine_edit path=project/art/walker.machine state=Move spread=true" --shot spread.png --size 1920x1080`.

![The State Machine view eight ticks into play: the character fading from Idle to Go, both boxes with their bars and the transition between them lit](../media/machine-live.png)

While the game plays, the view follows the selected character. A bar along the bottom of its state's box shows how far through its cycle it is; during a fade the state it leaves has one too, growing fainter, and the transition it took is lit. The side shows the parameters as they are at that moment: typing a value, or Set on a trigger, runs `machine_value id= name= value=`, which changes the playing character and not the file. A spread shows the shares the character plays with. The picture is `lathe --editor --project Walker.lathe --select Walker --act "machine_edit path=project/art/walker.machine" --view machine --play-ticks 8 --shot machine-live.png --size 1920x1080`.

### Rehearsing a machine

![The walker rehearsed beside its machine with the game stopped, fading from Idle to Go with both lit in the graph and the rehearsal's parameters on the side](../media/rehearse.png)

Rehearse in the bar shows the selected character alone beside the graph, on a floor in a world of its own, and plays its machine there without playing the game. The parameters on the side are then the rehearsal's own, and setting one leaves the file and the scene alone; the graph lights the state and the transition it is in as it does during play. Hold and Step take it on a tick at a time, and Start over puts the machine back at its start with the parameters the character has in the scene. Dragging turns the camera, Shift or the middle button with dragging moves it, the wheel comes closer, and a double-click frames the character. The scene stays as it is and nothing is added to the undo history.

What the character has in the scene goes into the rehearsal: its children, its [ties](#tying-joints), [swaying joints](#swaying-hair-tails-and-cloth-strips) and [goals](#reaching-aiming-and-looking-in-3d), and whatever those reach for, standing where it does from the character. Changing any of them, or the machine, shows at once, and the rehearsal goes on from the state it was in. Physics and the game's own systems do not run there. While the game plays, the view shows the playing character's pose instead.

The Animation view has a Rehearse of its own, with its own camera, which shows the character in the pose the view gives it.

| Action | What it does |
| --- | --- |
| `rehearse view= shown=` | Shows or closes the rehearsal of the `machine` or the `animation` view, `on` or `off`; switches it over without `shown` |
| `rehearse_play playing=` | Lets the machine's rehearsal go on, or holds it |
| `rehearse_step ticks=` | Holds it and takes it 1 to 3600 ticks on |
| `rehearse_restart` | Starts it over |
| `rehearse_set name= value=` | Sets a parameter for the rehearsal; a trigger is set by 1 |
| `rehearse_look view= yaw= pitch= distance=` | Turns the camera, in degrees and meters; frames the character with nothing given |

The picture is `lathe --editor --project Walker.lathe --select Walker --act "machine_edit path=project/art/walker.machine" --view machine --act "rehearse shown=on" --act "rehearse_set name=speed value=3.5" --act "rehearse_step ticks=12" --shot rehearse.png --size 1920x1080`.

### Choices and changes from outside

Add choice on a state that plays one clip lets it [choose between several](#choosing-a-clip). The side then lists its choices in order with what each waits for, and `Playing:` before the one picked while the game plays. The selected one (`machine_edit path= state= choice=`) can be given another clip, conditions, speed or side, moved up and down, or removed.

![A landing state's three clips with what each waits for, the hard landing playing](../media/choosing.png)

The picture is `lathe --editor --project Walker.lathe --scene land.scene --select "High fall" --act "machine_edit path=project/art/land.machine state=Land choice=1" --view machine --play-ticks 45 --shot choosing.png --size 1920x1080`.

A `.machine` file changed outside the editor is read again when it is saved, and the status line says so. A file that no longer reads shows its problem in the view.

Every change runs an action that rewrites the machine file and is one undo step. Undo and redo write the file back byte for byte, and characters using it read the new file on their next tick:

| Action | What it changes |
| --- | --- |
| `machine_state_add path= layer= name= clip= x= y=` | Adds a state playing one clip |
| `machine_state_set path= layer= state= name= clip= x= y= speed= speed_parameter= loop= blend_x= blend_y=` | Renames, moves or retimes a state, gives it one clip, or sets the parameters its spread reads; what is left out stays |
| `machine_state_remove path= layer= state=` | Removes a state and the transitions to and from it; a layer keeps one |
| `machine_start path= layer= state=` | Makes the layer start in a state |
| `machine_point_add path= layer= state= clip= x= y= speed= mirror=` | Adds a clip at a point of the state's spread |
| `machine_point_set path= layer= state= index= clip= x= y= speed= mirror=` | Moves a point, or changes its clip or speed or whether it is mirrored; what is left out stays. Returns the point's index, which changes when it passes another on a line |
| `machine_point_remove path= layer= state= index=` | Removes a point; a state keeps one |
| `machine_choice_add path= layer= state= clip= when= speed= mirror= place=` | Gives a state another clip to choose from: before the first that always plays, last when it has no conditions, or at a place in the list. Returns its index |
| `machine_choice_set path= layer= state= index= clip= when= speed= mirror= place=` | Changes a choice or moves it in the list; `when=none` makes it always hold, what is left out stays |
| `machine_choice_remove path= layer= state= index=` | Removes a choice; a state left with one clip just plays it |
| `machine_transition_add path= layer= from= to= when= blend= exit= sync=` | Adds a transition, from a state or `any` |
| `machine_transition_set path= layer= index= when= blend= exit= sync=` | Changes a transition; `when=none` makes it always go |
| `machine_transition_remove path= layer= index=` | Removes a transition |
| `machine_parameter_add path= name= kind= value=` | Adds a number or a trigger |
| `machine_parameter_set path= name= rename= value=` | Renames a parameter or sets its starting value |
| `machine_parameter_remove path= name=` | Removes a parameter nothing reads |
| `machine_clip_swap path= clip= to= id=@N` | In a machine made from another, plays `to` wherever the other plays `clip`; without `to`, the other's again. The character's clip lengths place the events and marks carried over |
| `machine_layer_add path= name= clip= from= mask= additive= weight= weight_parameter=` | Adds a layer with one state playing `clip`, or with the states of the machine `from` |
| `machine_layer_set path= layer= name= mask= additive= weight= weight_parameter=` | Changes a layer; `mask=all` moves every joint |
| `machine_layer_remove path= layer=` | Removes a layer; a machine keeps one |
| `machine_poses_start path=` | Gives the machine a [graph of poses](#wiring-poses) that shows what its layers showed |
| `machine_poses_stop path=` | Drops the graph, so the layers are put together in their order again |
| `machine_pose_add path= name= kind= layer= clip= amount= parameter= mask= x= y=` | Adds a pose; the first one is shown |
| `machine_pose_set path= pose= name= input= value= shown= layer= clip= amount= parameter= mask= x= y=` | Changes a pose, connects `value` to one of its inputs (`none` leaves it open), or shows it; what is left out stays |
| `machine_pose_remove path= pose=` | Removes a pose; the inputs it fed are left open |
| `machine_gesture_add path= name= clip= mask= additive= root_motion= blend_in= blend_out= blend=` | Adds a gesture with one section playing a clip |
| `machine_gesture_set path= gesture= name= mask= …` | Changes a gesture; what is left out stays |
| `machine_gesture_remove path= gesture=` | Removes a gesture |
| `machine_section_add path= gesture= name= clip= from= to= speed= arrive_from= arrive_to= next=` | Adds a section; the last one, when it ended the gesture, goes on to it |
| `machine_section_set path= gesture= section= name= clip= from= to= speed= arrive_from= arrive_to= next=` | Changes a section; `next=none` ends the gesture after it, `arrive_to=0` takes its arrival away |
| `machine_section_remove path= gesture= section=` | Removes a section; those that led to it go on to what followed it |
| `gesture_play id=@N gesture= section=` | While the game plays, plays a gesture on a character, or ends the one playing without `gesture` |
| `machine_event_add path= kind= clip= time= name=` | Puts an event on a clip, or a mark with `kind=mark`. Returns its index |
| `machine_event_set path= kind= index= time= name=` | Moves or renames an event or a mark |
| `machine_event_remove path= kind= index=` | Removes an event or a mark |

Conditions are written as parameter, test and value, separated by commas: `speed above 2, jump set`. The tests are `above`, `below`, `at_least`, `at_most`, `equal`, `not_equal`, `set` and `unset`, and a condition with only a parameter is `set`. An action that would leave the machine broken, such as removing a parameter a condition still reads, naming a state the layer does not have, or a test it does not know, is refused and changes nothing.