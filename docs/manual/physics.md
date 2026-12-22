# Physics

![The scene view paused 40 ticks into the tumble sample: a ball has rolled into a stack of crates, a cone and a cylinder have fallen, and the selected ball's collider is outlined in green](../media/physics.png)

Lathe's physics is written here (`src/physics`) and is deterministic: the same scene stepped the same ticks gives the same bits on every build and every run, so replays, rewinding and rollback see exactly the game that was played. It runs on the fixed tick, never on the frame.

## Bodies and colliders

Two built-in components make an entity take part, each editable in the inspector and saved in scenes:

| Component | Field | Default | Meaning |
| --- | --- | --- | --- |
| `rigid_body_3d` | `kind` | dynamic | dynamic falls and is pushed; kinematic moves only at its own velocity and pushes dynamic bodies out of its way; static never moves |
| | `mass` | 1 | kilograms; the inertia comes from the collider's shape, scaled to this mass |
| | `linear_damping`, `angular_damping` | 0, 0.05 | how fast moving and turning die away, per second |
| | `gravity_scale` | 1 | 0 floats, 2 falls twice as hard |
| | `velocity`, `angular_velocity` | 0 | meters a second, and radians a second about each axis; written back every tick, and game code may set them |
| | `sleep_time`, `asleep` | 0, off | how long the body has been still; a still body falls asleep and costs nothing until something touches it |
| | `can_sleep` | on | off keeps the body awake |
| | `lock_rotation` | off | on keeps the body from turning, as for a character |
| `collider_3d` | `shape` | box | box, sphere, capsule, cylinder or cone |
| | `size` | 1 1 1 | a box's full size in meters |
| | `radius`, `height` | 0.5, 1 | a sphere's, capsule's, cylinder's or cone's radius, and the full height of a capsule (caps included), cylinder or cone, along the entity's y |
| | `center` | 0 0 0 | where the shape sits from the entity's origin |
| | `friction`, `bounce` | 0.6, 0 | two colliders rub with the square root of the product of their frictions and bounce with the larger bounce |
| | `layer` | 0 | 0 to 31, filtered by the settings below |
| | `sensor` | off | a sensor reports what enters and leaves it and pushes nothing |

Collider sizes are multiplied by the entity's world scale, so a `collider_3d` with the defaults fits a `mesh_3d` of any shape and size. A collider with no rigid body is static: the ground, walls and other scenery need nothing else. A rigid body with no collider falls through everything.

Each tick the engine system `lathe_physics` places every body by its entity's world transform, steps them all, and writes back `position`, `rotation`, `velocity`, `angular_velocity`, `sleep_time` and `asleep` of the bodies that moved. A body under a parent keeps its place in the parent's frame. The components are the whole truth: a body appears, changes or disappears as soon as its components do, and only the bodies whose components changed are read again. Static bodies are never written.

Kinematic bodies move by their `velocity` and `angular_velocity`, not by setting `position`, so the bodies they carry get the motion too. A sleeping body wakes when something awake touches it, when its velocity is set, or when something it rested on goes away; to move a sleeping body by hand, set `asleep` off too.

## How it steps

Each tick is split into four substeps. Contacts are found by a bounding-volume tree and exact tests per shape pair: separating axes with face clipping for boxes, cylinders and cones, closest points for spheres and capsules. A pair gets up to four contact points with ids that last from tick to tick, so the impulses of the last tick start the next one and stacks stand still. Contacts begin 2 cm before two surfaces meet, which keeps fast bodies from passing through thin ones at ordinary speeds. The solver is a soft-step sequential impulse solver: soft contacts and joints, a relax pass, restitution after the substeps, and friction in a circle against the normal force. Bodies resting together form islands, and an island whose bodies have all been still for half a second sleeps.

1000 boxes falling onto a plane and piling up take about 3 ms a tick on one core of a Ryzen 7 5800X in a release build (`solver_thousand_boxes_fall_within_budget` holds the median tick under 8 ms).

## Collisions in game code

Every tick the system sends a `collision_3d` event when two colliders start touching and another when they stop:

| Field | Meaning |
| --- | --- |
| `a`, `b` | the two entities |
| `point`, `normal` | where they meet, and the normal from `a` to `b` |
| `speed`, `sliding` | how fast they came together along the normal, and across it, in meters a second, when they began to touch |
| `kind` | `COLLISION_BEGIN` or `COLLISION_END` |
| `sensor` | whether one of them is a sensor |

Events sent in the tick phase are read in the after-tick phase:

```
[[lathe::system ( after_tick )]]
void crunch ( lathe::events < lathe::collision_3d > hits, lathe::sounds out );

void game::crunch ( lathe::events < lathe::collision_3d > hits, lathe::sounds out ) {

	for ( const lathe::collision_3d& hit : hits )
		if ( hit.kind == lathe::COLLISION_BEGIN && hit.speed > 2.0f )
			out.play ( "crunch", hit.speed / 10.0f );

}
```

## Rays in game code

A system that takes `lathe::rays` can cast rays into the 2D or the 3D world, from any phase:

```
[[lathe::system ( tick )]]
void jump ( lathe::query < const lathe::position_2d&, lathe::rigid_body_2d&, const hero& > heroes, lathe::rays sight, const lathe::input& keys );

void game::jump ( lathe::query < const lathe::position_2d&, lathe::rigid_body_2d&, const hero& > heroes, lathe::rays sight, const lathe::input& keys ) {

	for ( auto [ at, body, who ] : heroes ) {

		lathe::hit below;
		lathe::vector2 feet = { float ( at.value.x ), float ( at.value.y ) - who.half_height };

		if ( ( keys.pressed & 1u ) && sight.cast_2d ( feet, { 0.0f, -1.0f }, 0.1f, below ) )
			body.velocity.y = 8.0f;

	}

}
```

`cast_2d ( from, direction, distance, out, layers, ignore )` and `cast_3d` take the start, a direction of any length, how far to look, a hit to fill, the layers the ray meets (all by default) and an entity to pass through, such as the one casting. They return whether anything was met; the hit holds the entity (`what`, a tile map's own entity for its tiles), the `point`, the surface's `normal` and the `distance` along the ray. Sensors are passed over. A ray sees the world as it is when it is cast, including what the system casting it has just written, and gives the same answer in a replay or after a rewind. All rays of a tick share one search tree, so casting thousands is cheap; it is cheapest in a system that does not write transforms, bodies or colliders between its rays. A system taking `lathe::rays` reads transforms, bodies, colliders and tile maps, which the schedule orders it by.

## Settings and layers

The `physics_settings` resource holds `gravity` (0, -9.81, 0), `gravity_2d` (0, -9.81), `substeps` (4, at most 16) and `layers`, 32 masks: two colliders touch only when bit `b` of `layers [ a ]` and bit `a` of `layers [ b ]` are both set, for `a` and `b` their layers. All bits are set at first, so everything touches everything.

## 2D bodies

`rigid_body_2d` and `collider_2d` work the same way on `position_2d` and `rotation_2d`, with `velocity` as a `vector2`, `angular_velocity` in radians a second and `collision_2d` events. A `collider_2d` is a box (`size`), a circle (`radius`) or a capsule (`radius` and `height`, upright). 2D bodies run on the same solver as 3D ones, held to the plane z = 0 and turning only about z, in a world of their own: 2D and 3D bodies do not touch each other. A `tile_map_2d` with `solid` on adds its painted tiles to the 2D world as static boxes, merged across runs of cells ([play.md](play.md#tile-maps)).

## In the editor

Entity, Physics body (`body_add id=@... kind=dynamic`) gives the selected entity a rigid body and a collider fitted to what it shows: a box for a cube, a sphere, a cylinder, a cone or a capsule for those, a flat cylinder that also fills the hole for a torus, a thin box for a card, a thin static box for a plane, and a box or a circle for a 2D shape. A selected collider is drawn as a green outline over the scene view, in 3D and in 2D.

`<samples>/room/tumble.scene` is a small scene to try it: press Play and a ball rolls into a stack of crates while a cylinder and a cone drop beside them. The picture above is `lathe --editor --scene <samples>/room/tumble.scene --play-ticks 40 --select Ball --view scene --shot docs/media/physics.png --size 1920x1080 --reference`.

## Not yet

Joints (fixed, hinge with limits and a motor, slider with limits, ball, distance and spring) and the other queries (shape cast, overlap and closest point) exist in `src/physics` but are not yet components or SDK calls. Convex hulls from model points, triangle meshes, height fields, compound bodies, time of impact for very fast bodies and running the solver across cores come later.