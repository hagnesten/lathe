# Mixing 2D and 3D

Every Lathe scene is a 3D space, and 2D content lives in it on planes ([play.md](play.md)). This page covers the features that cross between the two: playing a 3D scene as a 2D game.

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
- with `meshes` on, every `mesh_3d` entity with no collider and no model, as a box, ball, thin board, cylinder or cone of its shape.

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

Select the entity with the `flatten_3d` and the scene view draws the flattened collision in amber, in the plane through the entity it follows (or 50 meters in front of a camera that follows nothing), next to the green outlines of colliders. Entity, Turn flattened view (`flatten_turn by=1 id=@...`) turns the view by one step, or by `by` steps, -1 for the other way: in the editor it changes `turn` and the camera's rotation and place as one step that undo takes back; while playing it adds to `request`, so the game turns on its next tick. `id` may be left out to use the selected entity, or the scene's first `flatten_3d`. The inspector shows the step, the layers mask and the other fields like any component's.

`<samples>/room/flatten.scene` is the scene in the pictures. The picture above is `lathe --editor --scene <samples>/room/flatten.scene --select Camera --view scene --shot docs/media/flatten.png --size 1920x1080 --reference`, and the clip is `lathe --editor --scene <samples>/room/flatten.scene --view game --record docs/media/clip-flatten.png --record-ticks 150 --record-every 3 --size 1600x900`.

### Cost

The shapes are made again on every tick from the components, like all physics, so a solid added, moved or removed by game code counts on the next tick. A level of 500 blocks at scattered depths with 10 bodies in the view takes about 1.2 ms a tick on one core of a Ryzen 7 5800X in a release build, turns included (`flatten_large_level_steps_within_budget` holds the median tick under 8 ms).