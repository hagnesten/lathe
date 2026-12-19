# 2D animation

Skeletal animation for 2D characters (`src/animation`): bones, sprites bent by them, and the editor actions that make and bind them.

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