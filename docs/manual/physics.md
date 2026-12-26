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
| `collider_3d` | `shape` | box | box, sphere, capsule, cylinder, cone, model, wrap, pieces or heights |
| | `size` | 1 1 1 | a box's full size in meters |
| | `radius`, `height` | 0.5, 1 | a sphere's, capsule's, cylinder's or cone's radius, and the full height of a capsule (caps included), cylinder or cone, along the entity's y |
| | `center` | 0 0 0 | where the shape sits from the entity's origin |
| | `friction`, `bounce` | 0.6, 0 | two colliders rub with the square root of the product of their frictions and bounce with the larger bounce. Bodies in 2D, and 3D bodies held to a plane, get all of that friction. They used to slide as on ice, so older scenes with them end in other states than they did |
| | `layer` | 0 | 0 to 31, filtered by the settings below |
| | `sensor` | off | a sensor reports what enters and leaves it, also a body that already slept where it is put, and pushes nothing |
| | `part` | off | the collider belongs to the body of an entity above it in the hierarchy, as below |
| | `pieces`, `slack` | 16, 0.02 | for the shape `pieces`: the most pieces, 1 to 64, and how deep a hollow may be filled, as a share of the model's longest side |
| | `surface` | empty | a name for what it is made of, such as `steel`; queries give it as `lathe::event_key ( "steel" )` |
| | `model` | empty | the file a model, wrap or pieces shape is made from; empty takes the entity's own `model_3d` |

![Three crates let go at the top of three ramps, 82 ticks later: the one on ice has slid farthest, the one on wood a little, and the one on rubber has not moved. The Inspector shows the rubber ramp's Friction of 0.9 and its Surface](../media/friction.png)

Collider sizes are multiplied by the entity's world scale, so a `collider_3d` with the defaults fits a `mesh_3d` of any shape and size. A collider with no rigid body is static: the ground, walls and other scenery need nothing else. A rigid body with no collider falls through everything.

Each tick the engine system `lathe_physics` places every body by its entity's world transform, steps them all, and writes back `position`, `rotation`, `velocity`, `angular_velocity`, `sleep_time` and `asleep` of the bodies that moved. A body under a parent keeps its place in the parent's frame. The components are the whole truth: a body appears, changes or disappears as soon as its components do, and only the bodies whose components changed are read again. Static bodies are never written.

Kinematic bodies move by their `velocity` and `angular_velocity`, not by setting `position`, so the bodies they carry get the motion too. A sleeping body wakes when something awake touches it, when its velocity is set, when something it rested on moves or goes away, when something is put into it, or when it is moved itself. A body placed `asleep` that touches nothing yet waits where it is until something reaches it.

### What colliders are made of

![The scene view paused 72 ticks into a run: of three crates let go at the top of a ramp, the one on ice is well down it, the one on wood has just begun to slide and the one on rubber has not moved; a rubber ball has bounced up again beside a clay ball that lies still](../media/collider-surfaces.png)

`friction` and `bounce` decide how a collider slides and bounces, and `surface` names what it is made of so that game code can tell. The three lanes above are 20 degrees steep and have a friction of 0.02, 0.15 and 1; with the crates' 0.6 that makes 0.11, 0.3 and 0.77. A crate slides where that number is below the slope's 0.36, the tangent of its angle. The rubber ball has a `bounce` of 0.85, the clay ball none. The name alone changes nothing about the motion.

### Bodies of several colliders

![The scene view paused 35 ticks into a fall: a hammer has landed on a table and is outlined in green, handle and head, beside a rolling dumbbell](../media/parts.png)

Turn `part` on for a collider under a body, and it moves with that body as one solid: a table is a body with a top and four legs under it. Each part keeps its own shape, size, friction, bounce and `surface`, may sit at any depth below the body, and can be moved, added or removed while the game runs. The body's `mass` is shared out by volume, so it balances where the parts put its center. The space between parts is open: things pass under the table.

The body itself may have a collider or none. Its `layer` and `sensor` are those of its own collider, or of its first part when it has none. Collisions name the body, and queries name the part they met. A part with no body above it is a static collider. `collider_2d` has `part` as well.

### Colliders from models

![The scene view 110 ticks into a run: balls and crates have rolled down a hilly model into its valley, and the model's collider is outlined in green along every edge where the ground bends](../media/model-collider.png)

`model` makes every triangle of the model's rest pose solid from its front, for ground, caves and buildings; hollows stay hollow. It is for static and kinematic bodies. On a dynamic body it is taken as `wrap`: the hull around the model, with at most 48 corners, so a very round model is cut slightly small. Give a detailed model a simpler file in `model` to collide with fewer triangles than are drawn.

`pieces` splits the model into convex pieces that move as one body, so a moving ring keeps its hole and a bowl its hollow. Splitting stops once no hollow is filled deeper than `slack`, or at `pieces` pieces, and pieces that fill nothing together are joined again: a table comes out as its top and four legs. Each piece has at most 48 corners. More pieces follow the model closer and cost more contacts. The model should be closed, with its triangles facing out.

![The scene view paused 62 ticks into a fall: three rings lie stacked on a post, a fourth is landing on them with its pieces outlined in green, a bowl holds seven balls, and a ring with the shape wrap carries a ball over its filled hole](../media/pieces.png)

Things slide across the triangles of a `model` as over one surface. Where two triangles meet flat or in a hollow, a contact takes the normal of the surface and not of the edge between them, so nothing trips on a seam, and a real corner still pushes back like one. This holds within one model; two models laid side by side are still two shapes.

A triangle is solid from one side only: a body behind it passes through, so an open sheet such as a hill needs no thickness but does not hold from below. Mirroring the entity with a negative scale turns the triangles with it. When a model's file is saved again, its colliders follow at the next tick, and a file that cannot be read gives no collider.

### Ground from a picture of heights

![The scene view 150 ticks into a run: balls and crates have rolled down hills made from a gray picture and gathered in the hollows, and the ground is outlined in green as a grid that follows it, open at a hole](../media/heights.png)

`shape = heights` takes ground from a gray picture named by a `heights_3d` on the same entity. **Entity > Physics > Ground from heights** (`heights_add picture=land.png width=100 height=10`) adds both. With `shown=true` it also shows the ground, from a [`.land` file](importing.md#ground-from-heights) it writes beside the picture.

| Field | Default | Meaning |
| --- | --- | --- |
| `picture` | none | a picture or a [height file](importing.md#ground-from-heights); black is the lowest ground and white the highest; the top of the picture is toward -z, and where it is clear there is a hole |
| `size` | 100 10 100 | how wide the ground is, how high white stands above black, and how deep it is, in meters |

Each pixel is a corner of the ground, so a picture 257 pixels wide makes 256 squares, and one 16384 squares wide is the largest. Use a picture with 16 bits a dot, such as a PNG: with 8 bits there are only 256 heights, which shows as steps on high ground. Black lies at the entity's height, and the middle of the picture at its middle. One pixel that is at least half clear opens the squares around it.

The ground is solid from above and is for static and kinematic bodies. It takes less memory than a `model` of the same shape, and things slide over its squares as over one surface. [Navigation](navigation.md) walks on it, and saving the picture again changes it at the next tick. Turn `shown` on to draw it in the entity's material, or leave it off and show it with a `.land` file of the same picture and size, or with a model.

| Field | Default | Meaning |
| --- | --- | --- |
| `shown` | off | draws the ground; far ground is drawn with fewer triangles, so a large one stays light |
| `shadows` | on | the drawn ground throws shadows |

[Terrain](editor.md#terrain) is made and shaped in the scene view.

## How it steps

Each tick is split into four substeps. Contacts are found by a bounding-volume tree and exact tests per shape pair: separating axes with face clipping for boxes, cylinders and cones, closest points for spheres and capsules. A pair gets up to four contact points with ids that last from tick to tick, so the impulses of the last tick start the next one and stacks stand still. Contacts begin 2 cm before two surfaces meet. A dynamic body that moves farther in one tick than its own thickness is swept along its path and stops at the first surface it reaches, so a bullet does not pass through a thin wall or a sheet of triangles; two such bodies meet where their paths do. It bounces or slides on from there at the next tick. Sensors do not stop it, and one passed within a single tick may miss it. The solver is a soft-step sequential impulse solver: soft contacts and joints, a relax pass, restitution after the substeps, and friction in a circle against the normal force. Bodies resting together form islands, and an island whose bodies have all been still for half a second sleeps.

Separate groups of touching bodies are solved on all cores at once, and give the same bits however many there are.

### Worlds many kilometers wide

![A stack of twelve crates at rest in a street 26 km from the origin; the inspector shows the place of the selected one, x 20001.02 and z 16600](../media/far-street.png)

Nothing has to be set for a large world, and nothing moves to stay near the origin. Positions are kept in 64 bits, and the physics works out each body in 32 bits from the middle of the 128 m block it is in, so nothing is ever worked out more than 64 m from a middle, where a step of the numbers is 0.004 mm. A stack of boxes, a cloth, a rope, a car, a liquid or a character does the same 30 km out as at the origin, and passes from block to block without a jolt.

Points that game code gives and gets as `vector3`, as in rays and collisions, are in 32 bits. They are exact to about 0.06 mm one kilometer out and 2 mm 30 km out.

## Joints

![The scene view paused at tick 60: a door has turned on its hinge, a chain of links swings from the world, and the selected arm hangs at the edge of its cone, drawn in blue](../media/joints.png)

A `joint_3d` joins a body to another body or to the world. It sits on the body it holds, or on any entity that names the body in `body`:

| Field | Default | Meaning |
| --- | --- | --- |
| `body` | none | the body it holds; none for the entity it is on |
| `to` | none | the body it is joined to; none for the world |
| `kind` | ball | what it leaves free, below |
| `anchor` | 0 0 0 | where the two meet, in the frame of the entity the joint is on |
| `axis`, `side` | 0 1 0, 1 0 0 | the joint's axis and the direction its angles are measured from, in the same frame |
| `far_end` | 0 0 0 | for distance, spring and pull, the other end: in the frame of `to`, or in the world |
| `collide` | off | whether the two bodies still collide with each other |
| `limited`, `lower`, `upper` | off, 0, 0 | how far it may go: degrees for hinge, cone and per axis, meters for the others |
| `swing` | 0 0 | how far a cone tips about `side` and across it, in degrees |
| `motor`, `motor_speed`, `motor_strength` | off, 0, 100 | drives the free motion: degrees a second and newton meters for hinge, cone, wheel and per axis, meters a second and newtons for a slider |
| `length` | -1 | the length a distance or spring holds; -1 for the length it is made with |
| `hertz`, `damping` | 2, 0.5 | how stiff a spring, pull or wheel is, and how fast it settles, 1 without swinging past |
| `teeth` | 1 1 | the teeth of a gear's two wheels |
| `strength`, `turn_strength` | 0, 0 | the force in newtons and the torque in newton meters that break it; 0 never breaks |
| `broken` | off | set when it breaks; turn it off to join the bodies again where they are |
| `exact` | off | solves it together with the exact joints it is linked to, below |
| `force`, `torque`, `moved` | 0 | written every tick: what the joint carries, and how far it has turned (degrees), slid or stretched (meters) |

| Kind | Leaves free |
| --- | --- |
| `fixed` | nothing |
| `hinge` | turning about the axis |
| `slider` | moving along the axis |
| `ball` | turning every way |
| `cone` | tipping within `swing`, and twisting about the axis within the limits; for shoulders and hips |
| `distance` | everything but the length, or with limits a length between them, as a rope has |
| `spring` | everything, drawn toward its length |
| `pull` | everything, drawn toward `far_end` with at most `motor_strength` newtons; for dragging things |
| `wheel` | spinning about the axis, and moving along `side` on a spring within the limits |
| `gear` | `body` and `to` name entities that carry a hinge, wheel or slider, and turning one turns the other by their teeth |
| `per_axis` | what `joint_axes_3d` on the same entity says: each of the three moves (along `side`, across it, along the axis) and turns is loose, ranged or held, and each move can have a spring with its own target, `hertz`, `damping` and `strength` |

`joint_pose_3d` beside a cone or per axis joint is a motor that turns the body to `target`, a rotation from where the joint was made, with at most `strength` newton meters (0 for no limit). `spin`, in radians a second, is how fast the target itself turns.

Where the bodies are when a joint first appears is its rest place; angles and travel count from there. Changing `anchor`, `axis`, `side`, `far_end`, `kind`, `length` or the bodies makes it anew from where they are then. Any other change, a motor turned on for one, applies at once and wakes the bodies.

A long chain or a crane with a heavy load stretches and sags a little, because each joint is solved by itself and passes only part of the pull on. Turn `exact` on for its joints and they are solved together, so the parts stay where they meet however heavy the load is. It works for `fixed`, `hinge`, `slider`, `ball`, `cone`, a `per_axis` whose moves are all held, and a `distance` without limits. After every step the parts are put back on their joints, so a chain never opens a gap. Where the joints form a ring, one of them is solved by itself.

A joint that breaks sends a `joint_break` event with the `joint`, `force` and `torque`, read in the after-tick phase like a collision:

```
void game::snap ( lathe::events < lathe::joint_break > breaks, lathe::sounds out ) {

	for ( const lathe::joint_break& one : breaks )
		out.play ( "snap", one.force / 1000.0f );

}
```

![2D joints at tick 30: an arm its motor turns, a slider at its lower limit, a box on a spring, a ball pulled toward a point, and the selected box, drawn to its place and turned to its angle](../media/flat-joints.png)

`joint_2d` works the same way on 2D bodies: `fixed`, `pin` (a hinge), `slider`, `distance`, `spring`, `gear`, `wheel` and `pull`, with `axis` the direction a slider moves or a wheel's spring works. Two more kinds are for games seen from above and for things that keep a place:

| Kind | Does |
| --- | --- |
| `rub` | slows the body against the other one, or the world, with at most `motor_strength` newtons, and its turning with at most `turn_most` newton meters. It never drives the body back: a puck on ice, a crate seen from above |
| `follow` | draws the body to `far_end` and turns it to `angle`, in degrees, both in the frame of `to` or in the world, with at most `motor_strength` newtons and `turn_most` newton meters. `hertz` and `damping` say how stiffly. It still collides on its way: a drone beside its player, a platform a script moves |

### Servos and arms

![A yellow arm of four bars on a round foot while the scene plays, its tip on an orange ball. The selected bar shows the limits of its joint, and rings mark the goal it reaches for](../media/servos.png)

A `servo` beside a `hinge`, `pin` or `slider` holds the joint where it is told, for robots, cranes, turrets and lifts:

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | 0 | where to hold the joint: degrees for a hinge, meters for a slider, from where it was made |
| `speed` | 0 | how fast it goes there, in degrees or meters a second; 0 for at once |
| `hertz`, `damping` | 4, 1 | how stiffly it holds, and how fast it settles, 1 without swinging past. The same numbers feel the same whatever hangs on the joint |
| `strength` | 0 | the most it pushes, in newton meters or newtons; 0 for no limit |
| `lift` | on | carries the weight beyond the joint, so it does not sag |
| `goal` | | written every tick: where it is holding the joint now, on its way to `target` |

It takes the place of the joint's motor, and keeps within the joint's limits. A joint with a servo is always `exact`.

```
void game::close ( lathe::query < lathe::servo& > doors, const lathe::input& given ) {

	for ( auto [ door ] : doors )
		door.target = given.buttons & USE ? 90.0f : 0.0f;

}
```

`servo_reach` on the last part of an arm sets the targets for it. Every tick it follows the joints from this part to the first one that is fixed, each from its `body` to its `to`, and turns their servos so that `tip` gets to its goal:

| Field | Default | Meaning |
| --- | --- | --- |
| `to` | none | the entity to reach for; none for a place in the world |
| `goal` | 0 0 0 | the place to reach, in the frame of `to` or in the world |
| `tip` | 0 0 0 | the point of this part that should get there |
| `on` | on | off leaves the targets to you |
| `turns` | off | also turns this part as `to` is turned, which takes six joints to do in every direction |
| `left` | | written every tick: how far the tip is from its goal |

An arm stretches toward a goal it cannot reach. It does not look out for obstacles.

**Entity > Physics > Robot arm** (`arm_add joints=5`, `flat=true` for 2D) makes an arm and a ball for it to reach. A selected joint with a servo draws a short hand at its target, and an arm's last part a line from its tip to its goal.

## Ropes

![The scene view paused at tick 95: a heavy ball on a crane rope swings through a stack of crates, the selected rope hangs slack between two posts, and a lamp hangs from a bracket](../media/ropes.png)

A `rope_3d` ties a rope, cable or chain from its entity to another. It bends, sags, rests on what it meets, holds any load at its length, and can be reeled, cut and snapped. **Entity > Physics > Rope** adds one.

| Field | Default | Meaning |
| --- | --- | --- |
| `to` | none | what its far end is tied to; none leaves that end free |
| `along` | none | an entity with a [path](editor.md#paths) it is laid along when it first appears |
| `start`, `end` | 0 0 0 | where it is tied, in the frame of its own entity and of the other |
| `color` | tan | how it looks |
| `length` | -1 | its full length in meters; -1 for the distance it starts with, or 2 meters with a free end |
| `pieces` | 16 | how many straight pieces it bends between, up to 256 |
| `radius`, `mass` | 0.03, 1 | half its thickness, and what the whole rope weighs |
| `friction` | 0.6 | mixes with what it lies on as a collider's does |
| `bend` | 0 | how hard it is to bend, in newton square meters: 0 for rope, about 10 for a steel cable a centimeter thick, 100 and more for a rod |
| `damping` | 0.5 | the share of its speed it loses each second |
| `strength` | 0 | the pull in newtons that snaps it where it is tightest; 0 never snaps |
| `cut_at` | -1 | cuts it this far along, from 0 at the start to 1 at the end; set it again to cut it elsewhere |
| `layer`, `collide` | 0, on | what it touches; it never touches the two entities it is tied to, itself, or near an end the wall or beam that end is inside |
| `force` | 0 | written every tick: the pull where it is tightest |

An end tied to an entity with a body, or below one in the hierarchy, pulls on that body; any other end stays where its entity is and moves with it. With slack, a rope is laid in an even curve and hangs from there; the scene view shows it before the game runs. Changing `length` while the game runs reels it in or out, as a winch does:

```
void game::winch ( lathe::query < lathe::rope_3d& > ropes, const lathe::tick& now ) {

	for ( auto [ rope ] : ropes )
		rope.length -= 0.5f * static_cast < float > ( now.step );

}
```

To lay a rope over the ground, around a post or through a yard, give `along` an entity with a `path_3d`. The rope then begins at its `start`, follows every point of the path, and ends at `to`, or at the path's last point when it is tied to nothing. `rope_add along=@...` puts one on the path itself with enough pieces for its bends. With a `length` of -1 it is as long as the path. From there physics takes over: only its ends are held, so what has nothing under it falls. The path is read once, when the rope is laid, and moving it later does not move the rope. A path of the kind `line` builds nothing of its own.

A rope that snaps sends a `joint_break` event with its entity in `joint` and the pull in `force`. Rays, sweeps and collision events name the rope's entity. More pieces bend more smoothly and cost more; a piece much shorter than the rope is thick gains nothing.

`rope_2d` is the same rope in the 2D world, drawn in front of the scene.

## Cloth

![The game view paused while a flag flies from its pole, a curtain hangs from its rail, a cape blows from its wearer and a tablecloth lies over a crate](../media/cloth.png)

A `cloth_3d` turns its entity into cloth: a flat sheet, or a model cut from the same material. It hangs, folds, lies over other bodies and pushes them, flies in the wind and can tear. **Entity > Physics > Cloth** (`cloth_add hold=top`) adds a sheet, or makes cloth of the model an entity shows with `id=@...`.

| Field | Default | Meaning |
| --- | --- | --- |
| `model` | none | the model it is cut from; empty for a sheet |
| `picture`, `color`, `metal`, `rough` | none, light gray, 0, 0.9 | how it looks, from both sides |
| `size` | 2 2 | a sheet's width and height in meters |
| `columns`, `rows` | 24, 24 | the cells of a sheet, up to 255 each way; more fold finer and cost more |
| `hold` | top | what of a sheet stays with the entity: `loose` nothing, `top` the top edge, `corners` the two upper corners, `side` the left edge, `round` all four |
| `weight` | 0.2 | kilograms a square meter: 0.05 for silk, 0.2 for cotton, 0.6 for leather |
| `stretch`, `shear` | 0.005, 0.05 | the share it lengthens along its threads and along its diagonals when each meter of width pulls with 100 newtons |
| `bend` | 0.05 | how hard it is to fold, in newton millimeters: 0.005 for silk, 0.05 for cotton, 1 for leather |
| `strength` | 0 | the pull that tears it, in newtons a meter of width; 0 never tears |
| `damping` | 0.2 | the share of its speed it loses each second besides the air |
| `air` | 1.2 | the density of the air around it; 0 for none, and then no wind |
| `thickness`, `friction` | 0.01, 0.4 | how far it stays from what it touches, and how it rubs on it |
| `rate` | 480 | how many times a second it is solved. A large sheet that hangs still can have a lower corner 1 to 2 cm too high at 480; at 1920 its edge is level to a millimeter |
| `layer`, `collide` | 0, on | what it touches |
| `folds` | off | keeps its own layers apart, for cloth that falls on itself |
| `steps` | none | what is done to [its parts](#parts-of-cloth-and-soft-bodies) |

A `soft_pin_3d` holds cloth with an entity of its own: a hook, a hand, or the bone of a character for a cape. It takes every point within its `radius` when it appears, and always the nearest one, and carries them along from then on. It holds what `held` names, or the nearest cloth above it in the hierarchy. Destroying the pin lets go.

The [`wind_3d`](materials.md#wind) that sways the grass of a scene also blows its cloth and hair, at its `strength` times its `speed`: 4 meters a second for a new one. Set its `speed` to 0 to leave cloth and hair hanging still while the grass sways, or the cloth's `air` to 0 to keep one sheet out of it. A scene without a `wind_3d` or a zone has still air. For wind on cloth alone, or in a part of the scene with a shape of its own, use a [force zone](#force-zones) with a `flow`: `zone_add kind=wind` adds one that blows everywhere, and one with a collider blows only inside it. `gust` makes it swell and turn as it passes, so flags flutter. A flow needs no `drag` to blow on cloth. Pushes and pulls act on cloth as on one body, and in water it sinks slowly and drifts with the current.

Cloth that is pulled harder than its `strength` parts where the strain is greatest, at up to eight points a tick, and a tear runs on while the pull lasts.

A resting cloth sleeps until its pins, its settings or something it touches move. When its entity jumps, faster than 250 meters a second, the cloth goes with it as it hangs. Rays and sweeps do not meet cloth.

Cloths and [soft bodies](#soft-bodies) that `collide` lie on each other, slide and push, where their layers touch. They stay half of both thicknesses apart and rub with the geometric mean of both frictions. Those that are near each other are solved together, as often as the one with the highest `rate`. A cloth that something holds never counts as more than four times lighter than what lies on it, so a thin sheet with its edge held carries water and heavy soft bodies.

![The game view paused at tick 300: a tap has filled a sheet held at its corners until the water runs over its rim, a white sheet lies on a blue one over a cushion, and three soft boxes stand on each other](../media/soft-contact.png)

A cloth meets other bodies at its points, so thin things and sharp edges can show through between them; more cells or a greater `thickness` hide them.

## Soft bodies

![The scene view paused: two soft balls, a crate sunk into a mattress and a soft post bent by a ball; the chosen mattress is drawn with the cage of its outer cells](../media/soft-bodies.png)

A `soft_body_3d` turns its entity into something that gives way: jelly, foam, rubber, flesh. It is a ball, a box or a closed model, filled with a lattice of cells that squeeze, stretch and swell. It lies on other bodies and pushes them, and its entity moves and turns with it, so cameras, lights and children follow. **Entity > Physics > Soft body** (`soft_add shape=ball`) adds one, or makes the ball, box or model of an entity soft with `id=@...`; its rigid body and collider go.

| Field | Default | Meaning |
| --- | --- | --- |
| `shape` | ball | `ball`, `box` or `model` |
| `size` | 1 1 1 | the full size of a ball or box in meters |
| `model` | none | the closed model a `model` shape fills |
| `picture`, `color`, `metal`, `rough` | none, light gray, 0, 0.4 | how it looks |
| `cells` | 6 | cells along its longest side, up to 32; more bend finer and cost more |
| `mass` | 1 | kilograms |
| `stiffness` | 20 | how hard it is to squeeze, in kilopascals: 5 for jelly, 50 for a foam toy, 1000 for rubber |
| `bulge` | 0.4 | how much it swells sideways when squeezed: 0 for cork, 0.2 for foam, 0.4 for flesh, 0.49 for rubber, which keeps its volume |
| `damping` | 0.2 | the share of its speed it loses each second |
| `air` | 0 | the density of the air that slows it and blows on it; 1.2 for outdoor air |
| `friction` | 0.6 | how it rubs on other bodies |
| `rate` | 480 | how many times a second it is solved; very stiff bodies need more |
| `layer`, `collide` | 0, on | what it touches |
| `steps` | none | what is done to [its parts](#parts-of-cloth-and-soft-bodies) |

[Pins](#cloth) hold a soft body as they hold cloth, [force zones](#force-zones) pull it, and in water it floats as deep as it weighs. Moving its entity, from a script or the editor, moves it whole and keeps its shape and speed. It sleeps when it rests.

Soft bodies meet each other and [cloth](#cloth). Rays and sweeps do not meet them. Each meets rigid bodies at the points of its surface.

## Parts of cloth and soft bodies

![The Soft Steps view under the scene: a banner with four steps, the part of the picked one framed in the scene, and the map of its points](../media/soft-steps.png)

A cape is held at the shoulders, a banner has a heavy hem and a seam that tears, a cushion is firmer at its base. **Window > Debug > Soft Steps** (`soft_steps_show`) opens a view with a list of steps for the selected cloth or soft body. Each does one thing to one part of it, one after another.

| Step | Cloth | Soft body | What it does |
| --- | --- | --- | --- |
| `hold` | yes | yes | keeps the part at its entity |
| `free` | yes | yes | lets go of what `hold` or an earlier step holds |
| `firm` | yes | yes | makes it `amount` times as hard to stretch or squeeze |
| `bend` | yes | | makes it `amount` times as hard to fold |
| `weigh` | yes | yes | makes it `amount` times as heavy |
| `strong` | yes | | makes it `amount` times as hard to tear; below 1 for a seam that parts first. A thread is as strong as its weaker end |
| `cut` | yes | | takes the part out, leaving a hole |
| `finer` | from a model | | divides every triangle of the model into four, `amount` times over |

The part is a box in shares of the whole: `from` 0 0.9 0 `to` 1 1 1 is the upper tenth, whatever the size. `facing` takes only what faces a way within 45 degrees, `rim` only the open edges of a cloth, the ones around a hole too. `fade` lets the effect run out over a share of the box beyond the part. `hold`, `free` and `cut` take what is reached at least by half.

Because a part is a share of the box and not a list of points, the steps run again by themselves when the model file changes, when another model is chosen, or when a sheet gets more columns and rows.

The scene view frames the part of the picked step and marks the points it reaches, and the map beside the numbers shows the same from the flattest side, with rings around what is held. When the view is narrow, the list, the numbers and the map are three pages of it, and picking a step opens its numbers. A soft body with a held part stays with its entity instead of moving it: move the entity and the held part goes with it.

| Action | Does |
| --- | --- |
| `soft_step_add id= way= from= to= facing= amount= fade= rim=` | Adds a step at the end |
| `soft_step_change id= index= ...` | Changes one |
| `soft_step_move id= index= place=` | Puts it before or after others |
| `soft_step_remove id= index=`, `soft_steps_clear id=` | Takes one away, or all |
| `soft_steps_read id=` | Gives the steps, how many points each reaches, and the points, held points, faces and kilograms they leave, as JSON |
| `soft_steps_show index=` | Opens the view |

They are kept as text in the `steps` field of `cloth_3d` and `soft_body_3d`, so a script can set them too: `hold from=0,1,0; weigh amount=3 to=1,0.1,1`. A cloth or soft body whose steps change starts anew where its entity is.

## Hair

![Five heads side by side in the wind: long loose hair, a fringe, bristles, a mane and short fur; one shows its simulated strands as lines](../media/hair.png)

A `hair_3d` grows strands on a ball or a model and simulates them: they hang, bend, blow, keep their length and lie on what they touch. New hair already hangs at rest when the first tick is drawn. Only some strands are simulated; each lock that is drawn lies between the three nearest to it. **Entity > Animation > Hair** (`hair_add`) makes a ball with hair. With `id=@...` it grows hair on the ball or model an entity shows, or on the head of a character, whose joint then carries it.

| Field | Default | Meaning |
| --- | --- | --- |
| `joint` | none | the joint of the character above it that carries the hair; empty follows the entity |
| `model` | none | the surface it grows on; empty grows it on a ball |
| `size` | 1 1 1 | the full size of that ball in meters |
| `cover` | 0.55 | how far down from the top it grows: 0.5 the upper half, 1 all of it |
| `picture`, `color`, `rough` | none, brown, 0.5 | how it looks; the picture runs from root to tip and each lock takes its own column |
| `material` | none | a material that says how it looks instead; one with [`hair 1`](materials.md#hair) shines as strands do |
| `strands` | 200 | strands that are simulated, up to 1024 |
| `locks` | 2000 | locks that are drawn, up to 16384 |
| `points` | 10 | points along a strand, 4 to 32; more bend finer and cost more |
| `seed` | 1 | another number places the strands another way |
| `length`, `uneven` | 0.3, 0.2 | meters, and how much shorter the shortest strand is |
| `comb`, `lie` | 0 -1 -0.4, 0.8 | the way it is combed, and how flat: 0 stands straight out, 1 follows the comb |
| `width` | 0.004 | how thick a lock is at its root; wind pushes more on a wider one |
| `weight` | 1 | grams a meter of strand |
| `bend` | 0.2 | how hard it is to bend, in newton square millimeters: 0 for silk, 5 for bristles |
| `hold` | 0.02 | how hard it is pulled back to how it was combed, in newtons a meter, most at the root |
| `damping`, `air` | 0.5, 1.2 | the share of its speed it loses each second, and the density of the air around it |
| `thickness`, `friction` | 0.004, 0.3 | how far it stays from colliders, and how it rubs on them |
| `rate` | 480 | how many times a second it is solved |
| `layer`, `collide` | 0, on | what it touches |

[Force zones](#force-zones) blow and pull it. Hair a character carries stays outside the character's body without colliders. Moving its entity in one step, as a respawn does, takes the hair along as it hangs. Strands pass through each other, and rays and sweeps do not meet them.

## Liquids

![The game view paused: a crate and a ball float in a walled pool, a spout pours honey into a basin and a tap fills another](../media/pouring.png)

A `drops_3d` is a liquid made of drops: water, oil, honey. It pours, splashes, fills what holds it, runs out through gaps, and carries and pushes other bodies: things lighter than it float at their true depth. **Entity > Physics > Liquid** (`liquid_add kind=pool`) makes a pool a meter wide; with `id=@...` it turns the box an entity shows into liquid.

| Field | Default | Meaning |
| --- | --- | --- |
| `size` | 1 1 1 | the box around its entity it fills when it appears, in meters; 0 for none, when only spouts pour it |
| `spacing` | 0.1 | how far its drops lie apart, in meters |
| `most` | 4000 | the most drops there are at once; a full liquid fills and pours no more |
| `keep` | 0 | seconds until a drop dries up; 0 keeps them |
| `color`, `metal`, `rough` | blue, 0, 0.05 | how it looks; the last number of the color is how much it hides what is behind it |
| `density` | 1000 | kilograms a cubic meter: 1000 for water, 900 for oil, 1400 for honey |
| `thick` | 1 | how fast drops side by side take on one speed, per second: 1 for water, 20 for oil, 200 for honey |
| `cling` | 0 | how hard drops pull each other together, in meters a second squared; draws small amounts into beads |
| `friction` | 0.1 | how it rubs on other bodies |
| `damping` | 0 | the share of its speed it loses each second |
| `gravity_scale` | 1 | how much gravity it feels |
| `rate` | 240 | how many times a second it is solved; more holds deep liquid firmer and costs more |
| `layer`, `collide` | 0, on | what it touches |

A drop is a liter at a `spacing` of 0.1, and an eighth of one at 0.05: half the spacing shows finer, but takes eight times as many drops. Gaps narrower than a drop let nothing through. A liquid that lies still sleeps until something in it moves.

A `liquid_spout_3d` (`liquid_add kind=spout id=@...`) pours a `drops_3d`: the one it names, or its own, or the nearest one above it. It pours downward as its entity is turned, so a spout on a tilted entity makes a jet.

| Field | Default | Meaning |
| --- | --- | --- |
| `liquid` | none | the liquid it pours |
| `flow` | 10 | liters a second; below 0 it drains what comes within its `radius` |
| `speed` | 2 | how fast it leaves, in meters a second; faster when the opening is too small for the flow |
| `radius` | 0.1 | of its opening, in meters |

A `liquid_meter_3d` (`liquid_add kind=meter id=@...`) says how much liquid is inside its box, so that a glass can be full or a boat can sink. `size` is the box, turned with its entity, `liquid` the liquid it measures, or none for all, and `liters` is what is in it, written every tick.

[Force zones](#force-zones) push and pull liquid, except `water`. It lies in [cloth](#cloth), runs off it, and floats and pushes [soft bodies](#soft-bodies), where their layers touch. Two liquids pass through each other, and rays and sweeps do not meet it. For a lake that is only swum in and floated on, a `water` zone costs far less.

## Breaking things

![The game view paused: a ball has gone through a wall and a pebble through a pane of glass, a vase lies in shards and a post falls over its broken foot](../media/breaking.png)

A `breakable_3d` breaks its entity into pieces when something hits it hard enough. It works on what the entity shows: a cube, ball, cylinder, cone or a closed model. **Entity > Physics > Breakable** (`breakable_add id=@...`) adds one, with a collider when there is none, or makes a wall when nothing is chosen. The edges of the pieces are drawn while it is selected.

| Field | Default | Meaning |
| --- | --- | --- |
| `pieces` | 24 | how many it can break into, at most 256 |
| `seed` | 1 | another number breaks it another way |
| `crowd` | 0 | how much the pieces crowd around the first hit, as in glass: 0 cuts it beforehand, anything more when it is hit |
| `strength` | 50 | the hit it withstands, in newton seconds: 10 kg at 5 m/s hit with 50 |
| `reach` | 0.5 | how far from a hit, in meters, half of it arrives, so harder hits break more off |
| `hold` | bottom | where a thing that does not move is fixed: loose, bottom, top, sides or round |
| `density` | 2000 | what its pieces weigh, in kilograms a cubic meter; a dynamic body shares out its own mass instead |
| `keep` | 0 | seconds until loose pieces shrink away; 0 keeps them |
| `inside_color`, `inside` | gray, none | the color and the picture of the broken sides |
| `cuts` | none | how it was cut in the Cuts view; with any, `pieces`, `seed` and `crowd` are not used |

A hit is the speed at which two bodies meet, times the mass behind it; a heavy thing that only rests on it does not break it. The pieces near the hit come loose one by one. What is left stays in one part while its pieces touch each other, and parts that no longer reach the place where `hold` fixes them fall. A part breaks again when it is hit again. What hit it loses only the push that `strength` took, so a cannonball goes on through a wall.

The pieces fill the shape exactly, but each collides as the convex shape around it, so the pieces of a pipe or a bowl start out a little into each other and move apart.

The entity keeps the part that is still held, or else the largest. Each other part becomes an entity of its own with a `rigid_body_3d`, a `collider_3d`, a `breakable_3d` and a `broken_3d`, which says what it came from. `debris` in the [physics settings](#settings-and-layers) is the most loose parts there are at once; the oldest go first.

A [force zone](#force-zones) with `smash` breaks things without touching them: every piece in it comes loose from things whose `strength` is no more than `smash`. An explosion is a `draw` zone with a `pull` below 0 and `smash`, there for a few ticks.

### Shots and blows

![The game view paused: a pane with a hole from one shot, the shards around a second one coming loose, and the rest of the glass still in its frame](../media/shots.png)

A shot is a line and not a body, so the game says what it struck. A `hit_3d` event with `who`, the `point` and the `impulse` in newton seconds breaks a breakable thing when it is harder than its `strength`, pushes and turns a dynamic body where it lands, and makes a [character](animation.md#hits) react. A rifle bullet brings about 4, a punch 20. Shards fly off no faster than a 10 gram bullet with that impulse. A hit told in any phase lands in the next tick phase, once: told in `before_tick` it lands in the same tick, told in `tick` in the one after.

```
[[lathe::system ( tick )]]
void shoot ( lathe::events < shot > shots, lathe::rays sight, lathe::emit < lathe::hit_3d > hits );

void game::shoot ( lathe::events < shot > shots, lathe::rays sight, lathe::emit < lathe::hit_3d > hits ) {

	for ( const shot& from : shots ) {

		lathe::hit met;
		lathe::hit_3d hit;

		if ( !sight.cast_3d ( from.muzzle, from.way, 200.0f, met ) )
			continue;

		hit.who = met.what;
		hit.point = met.point;
		hit.impulse = { from.way.x * 4.0f, from.way.y * 4.0f, from.way.z * 4.0f };
		hits ( hit );

	}

}
```

For a bullet that goes on through what it breaks, send one for each thing [a line through walls](#lines-through-walls) gives, weaker each time.

`breakable_add kind=glass` makes a pane, or gives an entity the numbers of one: 120 pieces that crowd around the hit, held all round, a `strength` of 2 and a `reach` of 0.12, so a shot leaves a hole and the next one another. While playing, Play, Send a hit (`hit_send id= impulse= at=`) strikes anything without a weapon.

### What the game is told

Each break sends a `break_3d` event with the entity that broke (`whole`), what hit it (`by`), the `point`, the `impulse` and how many pieces came `loose`, read in the after-tick phase:

```
void game::shatter ( lathe::events < lathe::break_3d > breaks, lathe::sounds out ) {

	for ( const lathe::break_3d& one : breaks )
		out.play ( "crack", one.impulse / 1000.0f );

}
```

### Cutting it by hand

![The Cuts view: a wall cut into bricks, drawn apart, with one brick picked and another cut into shards](../media/cuts.png)

A brick wall breaks into bricks, a plank into splinters. Window, Cuts (`cuts_show`) opens a view where the selected breakable thing is cut into the pieces it will break into. While the view is open the scene view shows the pieces, and Apart draws them away from each other. In a narrow view the cuts and the list of pieces take turns; the two buttons at the left of the bar switch between them.

Choose how to cut, set the numbers and press Cut. It cuts the picked piece, or every piece when none is picked. Click a piece in the scene or in the list to pick it, and again to let it go.

| Cut into | What it leaves |
| --- | --- |
| Shards | `count` splinters of uneven shape; `seed` makes others |
| Slabs | `count` slices stacked along `along` |
| Bricks | bricks of `size` in rows up `along`, every second row moved by `shift` of a brick |
| Wedges | `count` slices of a cake around the axis `along`, which is `at` meters from the middle of the piece |
| Knife | two sides of a flat cut through the point `at` that faces `along` |
| Join | one piece out of two: pick the second with Shift |

`uneven` makes slabs and wedges differ in size. With Knife on, a line dragged over the thing in the scene cuts it where the line is, straight away from the camera.

The cuts are listed in the order they are made. Select one to change its numbers; all after it are made again on what it leaves. Pieces keep their numbers: a cut piece keeps its own for the first part, and the others get the next free ones. A cut whose piece is no longer there does nothing.

A part that hangs together only through what was cut away becomes a piece of its own. A joined piece collides as the pieces it was made of, so an L stays an L. A thing has at most 256 pieces.

| Action | What it does |
| --- | --- |
| `cut_add id= way= piece= count= ...` | Cuts into `shards`, `slabs`, `bricks` or `wedges`, with a `knife`, or does a `join` |
| `cut_change id= index= ...` | Changes the numbers of one cut |
| `cut_remove id= index=` | Takes a cut away, the last when `index` is left out |
| `cuts_clear id=` | Takes all of them away |
| `cuts_read id=` | Gives the cuts, and each piece with its volume, middle, size and the pieces it touches, as JSON |
| `cuts_show piece= apart=` | Opens the view |

## Voxel volumes

![The game view paused: a brick wall with two windows and a ragged hole, the top of a concrete pillar toppling off its stump, and a wooden beam cut in two](../media/voxels.png)

A `voxels_3d` is a block of small cubes, the cells. A breakable thing breaks along cuts made beforehand; a volume can be cut anywhere, again and again, and filled again, while the game runs. Use it for walls that bullets eat into, tunnels a player digs and ground that craters. **Entity > World > Voxel volume** (`voxels_add size="4 3 0.5" cell=0.1 kind=brick`) makes one with a collider; `moving=true` gives it a body.

| Field | Default | Meaning |
| --- | --- | --- |
| `kinds` | empty | the `.cells` file that says what cells can be made of; empty uses concrete, brick, wood, earth and steel |
| `size` | 4 3 0.5 | how large it is, in meters, around its middle; at most 1024 cells along a side |
| `cell` | 0.1 | the width of a cell, in meters |
| `kind` | 1 | the kind it is filled with, counted from 1; 0 leaves it empty |
| `hold` | bottom | where a volume without a moving body is fixed: loose, bottom, top, sides or round |
| `keep` | 8 | the fewest cells a loose piece needs to become a body; smaller ones are gone at once |
| `most` | 64 | the most loose pieces of it there are at once; the ones that have been loose longest go first |

The entity needs a `collider_3d` for bodies to touch the volume; its `friction`, `bounce`, `layer` and `sensor` count, and its shape does not. A volume scales by the x of its entity's scale, so its cells stay cubes. A standing volume collides exactly as its cells lie. A moving one collides as at most 64 boxes, so a very ragged piece is a little thicker than it looks.

### Cutting and filling

The game sends a `carve_3d` event with a `shape`: a ball, a box or a capsule, which is the way a ball takes from `at` to `to`. `into` names one volume; without it every volume the shape reaches is cut. With `power` at 0 every cell inside goes. Otherwise each kind of cell holds out against its `strength` in newton seconds, and the power of a ball or capsule falls to nothing at its rim, so the same blast digs deep into earth and hardly marks steel. A `fill_3d` puts cells of one `kind` in the same shapes, over what was there.

```
[[lathe::system ( tick )]]
void blast ( lathe::events < grenade > grenades, lathe::emit < lathe::carve_3d > cuts );

void game::blast ( lathe::events < grenade > grenades, lathe::emit < lathe::carve_3d > cuts ) {

	for ( const grenade& one : grenades ) {

		lathe::carve_3d cut;

		cut.at = one.place;
		cut.radius = 1.2f;
		cut.power = 20.0f;
		cuts ( cut );

	}

}
```

A [shot](#shots-and-blows) works on volumes too: a `hit_3d` that names one takes a cell out when it is harder than the cell's strength, and a larger crater the harder it is.

Cells hold each other by their faces. After a cut, what no longer reaches the side where `hold` fixes the volume comes loose and becomes an entity of its own with a `voxels_3d`, a `collider_3d` and a `rigid_body_3d` that weighs what its cells weigh. It falls, can be pushed and can be cut again. A volume with a moving body keeps its largest part and lets the others go with the speed they had.

Each volume that lost cells sends a `carved_3d` event with how many cells went, their middle and weight, and how many pieces came loose, for dust and sound.

A cut is worked out in whole numbers, so the same cuts in the same order leave the same cells on every system and in every build, and snapshots, saves, rewinds and replays hold the cells. In a networked game the server cuts, and players get the result: see [volumes that are cut](networking.md#volumes-that-are-cut).

### In the editor

Select a volume in the 3D scene view and a second row of tools appears: **Fill cells**, **Cut cells** and **Paint cells**. Drag over the volume to use the brush. Its outline shows what it reaches, and beside the buttons you set its kind, its shape (a ball, or a box in line with the cells) and how far it reaches.

- Fill adds cells where the pointer meets the volume, over what was there, and never beyond the volume's `size`. In an empty volume it begins at the far side.
- Cut takes cells out as deep as the brush reaches. Holding it still does not dig on: let go and drag again to go deeper.
- Paint turns the cells that are there into another kind and leaves the empty ones empty.

A drag is one step to undo. Esc, another tool or a second click on the button puts the brush down.

![The 3D scene view: the cell brush cuts a groove into a brick wall that has a painted band of wood and a steel block](../media/voxels-brush.png)

The actions work by numbers. `voxels_carve` and `voxels_fill` also work while the game is stopped. The volume then begins the game that way, and each is one step to undo:

```
voxels_carve id=@10 shape=box at="1.5 2.2 0" size="1.2 1.4 1"
voxels_fill id=@10 shape=box at="0 0.3 0" size="8 0.6 1" kind=concrete
```

`voxels_model` makes a volume in the shape of a model, standing where the model would stand at the middle of the world. A cell is filled when its middle is inside the model. Each part of the model becomes the kind its material is named after, or else the kind closest to the part's own color; the pictures on it are not looked at. To keep the model's own colors, name a `.cells` file in `kinds` that does not exist yet: it is written with one kind for each material, with its color, roughness, metal and glow, and you set the weights and strengths in it. The model has to be closed: rows of cells that enter it and never leave stay empty, and the action says how many there were.

```
voxels_model path=art/statue.glb cell=0.05 scale=2 kind=concrete
voxels_model path=art/robot.glb cell=0.04 kinds=art/robot.cells moving=true
```

| Action | What it does |
| --- | --- |
| `voxels_add size= cell= kind= moving=` | Makes a volume |
| `voxels_model path= cell= scale= kind= kinds= moving= id=` | Makes a volume in the shape of a model, or with `id` makes that volume again where it stands |
| `voxels_carve id= at= shape= to= radius= size= power=` | Cuts it: at once while stopped, on the next tick while playing |
| `voxels_fill id= at= shape= to= radius= size= kind=` | Fills it with a kind, by name or number |
| `voxels_paint id= at= shape= to= radius= size= kind=` | Turns the cells that are there into another kind, while stopped |
| `voxels_brush mode=fill shape= radius= kind=` | Takes up the brush for the selected volume, or puts it down |
| `voxels_kinds id= path=walls.cells` | Writes the engine's kinds to a new file and has the volume use it |
| `voxels_read id=` | Gives its size in cells, and the cells and weight of each kind, as JSON |

### Kinds of cells

A `.cells` file is text. It starts with `lathe cells 1`, and each kind is a name and its settings, up to 255:

```
lathe cells 1

kind "brick"
color "#94523c"
rough 0.9
weight 1900
strength 2

kind "ember"
color "#401008"
glow "#ff5a1e"
bright 4
weight 900
strength 0.5
```

| Setting | Default | Meaning |
| --- | --- | --- |
| `color` | white | its color |
| `rough`, `metal` | 0.8, 0 | how rough and how metallic it looks, from 0 to 1 |
| `glow`, `bright` | black, 1 | the color it shines in, and how strongly |
| `weight` | 2000 | kilograms a cubic meter |
| `strength` | 1 | the push a cell withstands, in newton seconds |

A saved file changes the volumes on the screen at once. New kinds go at the end, since cells are kept by number.

## Takes

![The game view paused with a take run backward: a wall, a pane and a tower on the way back into one piece, the ball flying out of the hole](../media/physics-takes.png)

A take is a recording of physics that a game plays back: a building that falls the same way every time, a wave of cloth, a wall that puts itself together again. It holds the moving bodies, the broken pieces, the cloth, the soft bodies and the liquids of an entity and all below it.

Put what belongs together under one entity, choose that and use **Entity > Animation > Record take** (`sim_take id=@... seconds=5`). The scene runs from its start in a copy, the entity gets a `take_3d`, and the recording is written as a `.take` file. Record again after a change to the scene. While the entity is selected, the way of every body is drawn.

| Field | Default | Meaning |
| --- | --- | --- |
| `take` | | the file |
| `start`, `end` | 0, 0 | the seconds of the recording to play; an `end` of 0 is its last |
| `speed` | 1 | how fast it plays; below 0 it runs backward |
| `after` | stay | at the end: stay as it lies, play again, return the way it came, or let go |
| `at` | 0 | the second it is at |
| `playing` | on | off holds it still |

What a take moves pushes other bodies aside and is not moved by them. A wall in a take breaks when the recording says so, whatever hits it. With `let go` at the end everything goes on as ordinary physics, at the speed it had.

The recording plays where its entity stands when it begins, turned the way that is turned, so it can be played in another place than it was recorded. It finds the entities below by their names, so a name changed after the recording takes that entity out. Something the game destroyed during the recording, other than a loose piece, stays where it was last.

With `playing` off in the scene everything waits as the recording begins, until game code turns it on. Turning `begun` off plays it from the beginning again. A `take_event` with the entity (`one`) and the second (`at`) comes each time it reaches its end:

```
void game::fallen ( lathe::events < lathe::take_event > ends, lathe::sounds out ) {

	for ( const lathe::take_event& one : ends )
		out.play ( "dust", one.at > 0.0f ? 1.0f : 0.5f );

}
```

| Action | What it does |
| --- | --- |
| `sim_take id= seconds= file= every=` | Records an entity and all below it; without `file` as `takes/` and its name. `every` keeps the shape of soft things every so many ticks, 2 when left out |
| `sim_take_read id=` | Gives the length of its take, the bodies with when each appears and goes, and the soft things, as JSON |

## Force zones

![The scene view paused at tick 240: a raft carrying a crate, a ball and a barrel float in a block of water and drift with its flow, and a stone lies on the bottom](../media/force-zones.png)

A `force_zone_3d` acts on every dynamic body inside the collider of its own entity. Make the collider a `sensor` so bodies can enter; any shape works but `model`. With no collider on its entity, a zone reaches everywhere: a wind over the whole level, or a sea whose surface is at the entity's height.

| Field | Default | Meaning |
| --- | --- | --- |
| `kind` | push | push, draw, water or climb, below |
| `push` | 0 10 0 | for push, the force, turned with the entity; for climb, the side it is climbed from |
| `pull` | 10 | for draw, the force toward the entity; below 0 drives away |
| `near` | 1 | for draw, the distance at which the pull is full; closer in, it eases to nothing at the middle |
| `fade` | none | for draw, how the pull falls off farther out than `near`: not at all, with the distance, or with its square |
| `density` | 1000 | for water, kilograms a cubic meter |
| `flow` | 0 0 0 | how fast the air or water itself moves, turned with the entity; it blows on [cloth](#cloth) |
| `gust` | 0 | how much the air swells and turns as it passes cloth: 0 is steady, 1 is stormy |
| `smash` | 0 | breaks [breakable things](#breaking-things) inside whose `strength` is no more than this |
| `drag`, `turn_drag` | 0, 0 | how fast a body takes on the flow's speed and stops turning, per second |
| `layers` | all | the physics layers it acts on, a bit each |
| `by_mass` | on | push and pull give every body the same acceleration, in meters a second squared; off gives every body the same force, in newtons |

`push` blows bodies one way, as a fan or a lift does. `draw` pulls them to its middle, as a planet or a magnet does.

`water` lifts a body by the weight of the water it displaces, at the middle of the part that is under, so light things float at their true depth, tall ones tip over and a raft leans under a load. The surface is flat, at the top of the collider along the entity's own up; with a [`water_3d`](play.md#open-water) on the same entity it has that water's waves. Its drag counts by the water displaced: a body as heavy as the water it displaces takes on the flow at the rate `drag` says, a heavier one more slowly. Without drag a floating body bobs for a long time.

`climb` leaves bodies alone and is a [ladder](#ladders) for walkers.

A resting body sleeps in a zone as it does elsewhere, and wakes when the zone changes, moves or goes away. Zones add up where they overlap.

`force_zone_2d` does the same for 2D bodies, with a `density` of 2 kilograms a square unit.

Entity, Physics, Force zone (`zone_add kind=water`) makes a zone, or turns the space of an entity into one with `id=@...`. A selected zone draws the arrow of its push or flow, the ring where its pull is full, its water level, or a ladder's rungs.

## Conveyors and one-way ground

![The scene view with a conveyor selected: crates ride the belt onto a turntable, and a crate and a ball stand on a shelf they were thrown up through](../media/conveyors.png)

A `conveyor_3d` on the entity of a collider makes the collider's surface run while the collider itself stays where it is. Whatever touches it is carried by friction, so a slippery crate takes longer to come up to speed and a heavy push still slides it.

| Field | Default | Meaning |
| --- | --- | --- |
| `speed` | 1 0 0 | how fast the surface runs, in meters a second, turned with the entity |
| `turn` | 0 | how fast it turns about the entity's own up, in degrees a second: a turntable |

Every side of the collider runs the same way. Changing the speed wakes what lies on the belt; bodies do not fall asleep on one that runs.

A `one_way_3d` lets bodies through its collider from every side but one, for ledges to jump up through.

| Field | Default | Meaning |
| --- | --- | --- |
| `open` | 0 1 0 | the side that holds, turned with the entity |
| `spread` | 60 | how far from `open` a surface may lean and still hold, in degrees |

A body that turns back while it is still partly inside falls out again. Rays and shape casts from game code meet one-way ground from both sides.

Both work on a collider of its own and on a part of a larger body, where each part runs by itself. `conveyor_2d` and `one_way_2d` do the same for 2D bodies, and on the solid tiles of a tile map; in 2D `turn` spins the surface about the entity's middle, as a roller does.

Entity, Physics, Conveyor (`surface_add kind=conveyor` or `kind=one_way`) makes a slab of either kind, or adds one to the entity named with `id=@...`. A selected one draws an arrow along its speed or toward the side that holds, and a ring when it turns.

## Vehicles

![The scene view paused at tick 145: a red car leaves a ramp with its wheels hanging, each drawn as two rings with the way its spring moves](../media/vehicles.png)

A `vehicle` on an entity with a dynamic body drives it: on wheels, on tracks or on air. It faces its entity's -z. Each wheel is an entity directly below it with a `vehicle_wheel`, placed where the wheel should stand while the vehicle rests; the springs are set to hold it there whatever it weighs. **Entity > Physics > Vehicle** adds a whole one.

Game code sets the first five fields:

| Field | Meaning |
| --- | --- |
| `throttle` | the pedal, 0 to 1; below 0 brakes, and backs up once it stands |
| `steer` | -1 fully left to 1 fully right |
| `brake` | 0 to 1, on every wheel |
| `hold` | 0 to 1, the hand brake |
| `gear` | with `automatic` off, the gear to drive in: 0 is neutral, -1 reverse |

```
void game::drive ( lathe::query < lathe::vehicle& > cars, const lathe::input& given ) {

	for ( auto [ car ] : cars ) {

		car.throttle = -given.move.y;
		car.steer = given.move.x;
		car.hold = given.held ( HAND_BRAKE ) ? 1.0f : 0.0f;

	}

}
```

`move.y` is negative for forward. The driving [starter](editor.md#starters) is a whole game built this way, with a camera behind the car.

The rest of a `vehicle` says how it is built:

| Field | Default | Meaning |
| --- | --- | --- |
| `kind` | wheels | wheels; tracks, where the wheels of a side turn as one and the sides run apart to steer; or hover, where each wheel is a cushion of air |
| `steer_rate`, `steer_ease` | 3, 30 | how fast it steers, in full turns a second from straight, and the speed in meters a second at which it steers half as far |
| `torque`, `idle`, `peak`, `limit` | 300, 900, 4000, 6500 | the engine's greatest torque in newton meters, and its speeds with the pedal up, at the greatest torque and at most, in turns a minute |
| `engine_inertia`, `engine_drag` | 0.2, 0.2 | how slowly the engine changes speed, and how hard it slows the car with the pedal up, as a share of its torque |
| `gears`, `low_gear`, `high_gear`, `reverse_gear`, `final_gear` | 5, 3.6, 0.8, 3.4, 3.7 | how many gears, turns of the engine for one of the axle in the first, the highest and reverse, and turns of the axle for one of the wheels |
| `shift_up`, `shift_down`, `shift_time` | 5700, 2200, 0.25 | the engine speeds at which it changes gear, and the seconds that takes |
| `split`, `split_torque` | open, 400 | how the driven wheels share the torque: open gives each the same, limited holds their speeds together with up to `split_torque`, locked always |
| `assist` | 1 | how far it eases the engine and the brakes to keep the wheels from slipping: 1 pulls away and stops hardest, 0 lets them spin and lock; the hand brake always locks |
| `drag`, `press` | 0.45, 0 | the air's drag and its push down, in newtons at 1 meter a second; both grow with the square of speed |
| `lean`, `sway` | 0.6, 0.3 | how far cornering tips it, 1 for as far as its height says, and how stiffly a bar between the two wheels of an axle holds it level |
| `balance` | 0 | above 0 it is held upright and leans into curves as a rider does it, for bicycles and motorcycles; 1 is a sure hand |
| `turn_torque`, `turn_speed` | 20000, 70 | what turns tracks and hovers, in newton meters, and how fast at most, in degrees a second |
| `thrust`, `glide` | 12000, 2 | what drives a hover, in newtons, and how fast it stops sliding sideways, per second |
| `engine_speed`, `speed` | | written every tick: turns a minute, and meters a second forward |

A `vehicle_wheel`:

| Field | Default | Meaning |
| --- | --- | --- |
| `radius`, `width`, `mass` | 0.35, 0.22, 18 | the wheel, in meters and kilograms |
| `up`, `down` | 0.1, 0.15 | how far it rises and drops from where it was placed |
| `hertz`, `damping` | 1.7, 0.5 | how often a second the body swings on its spring, and how soon that dies away; 1 does not swing |
| `turn` | 0 | how far it turns at full steering, in degrees; below 0 for a rear wheel that turns against the front. The wheel inside a curve turns further by itself |
| `driven` | off | the engine drives it |
| `brake`, `hold` | 1500, 0 | the torque of the brake and of the hand brake, in newton meters |
| `grip`, `side_grip` | 1.1, 1 | the most it pushes along and holds sideways, as a share of the weight on it; set them from what is in `ground` for ice or mud |
| `peak_slip`, `side_peak_slip`, `slide` | 0.1, 0.14, 0.8 | how far it slips when it grips most, and what is left of the grip once it slides |
| `rolling` | 0.015 | how hard the ground slows its rolling, as a share of the weight on it: sand is about 0.3 |
| `touching`, `ground`, `point`, `load`, `slip`, `skid` | | written every tick: whether, on what and where it touches, the weight on it in newtons, its slip with 1 where the grip is greatest, and how fast it slides over the ground, for smoke, marks and sound |

The step moves, steers and rolls the wheel's entity, so put what it looks like on an entity below it.

Vehicles can be built and broken up while the game runs. A new `vehicle_wheel` below a vehicle is a wheel from the next tick on, and all springs are set anew for what they then carry. One that is taken away, moved out of the vehicle or destroyed leaves the other springs as they are, so the car sinks at that corner. To move a wheel, set its position and turn `homed` off.

Springs, tires and engine run in steps of their own of about 1/480 of a second inside every tick, so a car drives nearly alike at any tick rate: a six second course of pulling away, two curves and braking ends within 5 cm of the same place at 30 to 1000 ticks a second. A parked car stays where it is on a slope with `hold` on, and sleeps. Wheels push back on what they stand on, so a car rocks the ferry it drives onto.

On a hover, `up`, `down`, `hertz` and `damping` say how it floats, and a cushion reaches `radius` below itself; `brake` slows it with its thrust.

Entity, Physics, Vehicle (`vehicle_add kind=wheels`, `tracks` or `hover`) makes a plain one, or gives the entity named with `id=@...` a body, a collider and wheels that fit its size. A selected vehicle draws every wheel as two rings, the way its spring moves, and while the game runs a line at each wheel as long as the load on it.

A car in 2D is made of a 2D body and two circles on joints of kind `wheel`, each with its own spring and motor.

## Walkers

![The scene view paused at tick 70: a blue walker climbs steps, a crouched one rides a lift, and the selected ball's path is drawn ahead of it in green, down to the ground and up again](../media/movement.png)

A `walker` is a person or creature that walks, jumps, crouches, climbs steps, swims, slides along walls and is carried by what it stands on. It is an upright capsule whose feet are at the entity's origin. Placed at the height of the floor, or sunk into it no deeper than its `step`, it starts out standing on it. It needs no rigid body or collider; add a `collider_3d` if rays and other bodies should meet it.

| Field | Default | Meaning |
| --- | --- | --- |
| `radius`, `height`, `crouch_height` | 0.35, 1.8, 1.2 | the capsule, standing and crouched |
| `step` | 0.35 | the highest step it walks up or down without leaving the ground |
| `slope` | 50 | the steepest ground it stands on, in degrees; steeper ground is a wall |
| `speed`, `crouch_speed` | 5, 2.5 | meters a second |
| `acceleration`, `braking`, `air_acceleration` | 50, 50, 10 | how fast it reaches the wished speed on the ground, stops, and turns in the air |
| `jump_height` | 1 | how high its feet rise, in meters |
| `late_jump`, `early_jump` | 0.1, 0.1 | seconds after walking off an edge in which a jump still counts, and before landing in which one is remembered |
| `gravity_scale`, `mass` | 1, 80 | how hard it falls, and how hard it pushes the bodies it walks into |
| `swim_speed`, `swim_acceleration`, `swim_braking` | 2, 8, 10 | meters a second in water, and how fast it reaches that and stops |
| `swim_rise` | 0.6 | how fast it drifts up while it is not asked to go up or down |
| `swim_depth` | 0.75 | the share of its height under water when it floats |
| `swim_jump_height` | 1.6 | how high its feet rise in a jump out of the water |
| `climb_speed`, `climb_acceleration` | 2.5, 25 | meters a second on a ladder, and how fast it reaches that and stops |
| `climb_jump_speed` | 3 | meters a second away from the ladder in a jump off it |
| `layers` | all | the layers it collides with |
| `wish` | 0 0 0 | where it should go, 1 long for full speed; `y` counts only in water and on ladders |
| `jump`, `crouch` | off | jump at the start of the next tick; crouch while on, and stand up when there is room |
| `drop` | off | fall through one-way ground while on |
| `order_count`, `orders` | 0 | what is asked inside the next tick, each with its moment; at most 16, used instead of `wish`, `jump`, `crouch` and `drop` when there are any |
| `grounded`, `crouched`, `swimming`, `climbing`, `velocity`, `ground`, `stands_on` | | written every tick: how it stands, moves and on what |
| `carry`, `carried` | 0 0 0, 0 | meters it goes in the next tick on the ground, and the share of its own walking they replace, from 0 to 1; used up by that tick |

The remaining fields hold what it remembers from one tick to the next. To launch a walker, set `velocity` and turn `grounded` off.

`walker_steer` fills the orders from a tick's input, so a key acts at the moment it went down or up and not at the next tick:

```
[[lathe::system ( tick )]]
void steer ( lathe::query < lathe::walker& > heroes, const lathe::input& given, const lathe::tick& now );

void game::steer ( lathe::query < lathe::walker& > heroes, const lathe::input& given, const lathe::tick& now ) {

	for ( auto [ who ] : heroes )
		lathe::walker_steer ( who, given, now.step, JUMP, CROUCH, DROP );

}
```

It walks where `move` points as seen along `aim`, -z when the aim is 0, and follows both as they change inside the tick. `JUMP`, `CROUCH` and `DROP` are action bits, as in `buttons`. In water a held `JUMP` swims up and a held `CROUCH` down.

A character's walker goes as far as its clips' [root motion](animation.md#root-motion) does: the animator fills `carry` before each step, and `wish` counts again when the clip lets go or the walker leaves the ground. While a gesture brings the character to its `arrive_3d`, the walker leaves the way to it.

The system `lathe_movement` moves walkers before the physics step. It works each stretch between two orders out as an exact arc, and solves for the moments it meets, leaves or lands on something, so the same timed input takes a walker to the same place at any tick rate. At 30, 60, 64 and 128 ticks a second, a six second run over steps, along walls, up a slope and through four jumps ends within a millimeter of where 1000 ticks a second takes it, with every landing within 0.2 ms. Sliding around a rounded corner, or turning while walking, can differ by up to a centimeter and a half.

Each jump, landing, step off an edge and bump sends a `walker_event`, read in the after-tick phase, with `walker`, `other`, `point`, `normal`, `speed` and `kind` (`WALKER_LEFT`, `WALKER_JUMPED`, `WALKER_LANDED`, `WALKER_BUMPED`, `WALKER_SWIM_BEGAN`, `WALKER_SWIM_ENDED`, `WALKER_CLIMB_BEGAN`, `WALKER_CLIMB_ENDED`). `fraction` says how far through the tick it happened, from 0 to 1.

A walker swims in every [force zone](#force-zones) of kind `water` that lies level, once more than `swim_depth` of its height is under. It wades through less. The current carries it, it floats at the surface, a jump there takes it out, and it stands up where the ground comes within its depth. The zone's collider must be on one of the walker's `layers`. A swim from a dive to a walk ashore ends within 5 mm of the same place at 30 to 1000 ticks a second.

On an entity with a `position_2d` a walker moves in the 2D world, along x.

### Ladders

![A selected ladder in the scene view with its outline and arrow, one walker at its top, one on the floor it leads to, and one hanging still on the ladder beside it](../media/ladders.png)

A [force zone](#force-zones) of kind `climb` is a ladder, a pipe or a wall of vines. Entity, Physics, Force zone with `zone_add kind=climb` makes one 4 meters high, or turns an entity's space into one with `id=@...`. Its box is where hands and feet find hold: a few centimeters deep in front of the wall, from the ground up to the floor the ladder leads to. Selected, it draws its rails and rungs, and an arrow on the side it is climbed from.

`push` is that side, turned with the entity. A walker that walks against it climbs up at `climb_speed`, one that walks away from it climbs down, and one that walks along it climbs sideways, so `walker_steer` needs no key for ladders. At the top it goes over the edge onto the floor. One that walks off that floor over the ladder, or falls past it, takes hold. A walker that only passes by on the ground does not.

With nothing asked it hangs still. A jump leaves the ladder backward and `jump_height` up, and `drop` lets go until it is walked against again. A `flow` carries the climber along, as an escalator would.

With `push` straight up, and always in the 2D world, a ladder has no side: `wish.y` above 0 takes hold and climbs, below 0 climbs down, and it holds the walker at its top instead of letting it over.

A climb begins and ends at its moment inside the tick, with a `walker_event` for each. Up a ladder, over the top, back down and off with a jump ends within 5 mm of the same place at 30 to 1000 ticks a second. Ladders do nothing to bodies, cloth or liquids.

## Throws

A `thrown` entity flies, bounces, slides and comes to rest as a ball, on arcs worked out the same way: a grenade, a ball or a shell. It takes no rigid body.

| Field | Default | Meaning |
| --- | --- | --- |
| `velocity` | 0 0 0 | meters a second; written back every tick |
| `spin` | 0 0 0 | radians a second about each axis; it turns the entity and does not bend the path, and becomes a roll at the first touch |
| `moment` | 0 | how far through its first tick it is let go, from 0 to 1: the `fraction` of the input event that threw it |
| `radius` | 0.1 | the ball's, in meters |
| `gravity_scale` | 1 | 0 flies straight |
| `bounce`, `friction` | 0.4, 0.3 | the part of its speed a bounce gives back, and how hard surfaces hold it |
| `rest_speed` | 0.3 | a bounce slower than this slides on instead |
| `layers`, `thrower` | all, none | the layers it meets, and an entity it passes through |
| `ground`, `sliding`, `resting` | | written every tick |

Each touch sends a `thrown_event` with `thrown`, `other`, `point`, `normal`, `speed`, the `fraction` of the tick, and `rested` when it has come to rest. The same throw comes to rest within a millimeter of the same place at 30, 64, 128 and 1000 ticks a second. To throw a resting ball again, set `velocity` and turn `resting` off.

## Enclosures

![The scene view paused at tick 220: a turning station holds crates and balls against its rim, and the selected wagon carries what fell into its box](../media/enclosures.png)

An `enclosure` gives what is inside an entity physics of its own: the decks of a ship, the rim of a space station, a train, a lift, a planet, a room that must not feel its neighbors. The bodies, colliders, joints, ropes, cloth, liquids, zones, vehicles, ragdolls, walkers and throws among its children, at any depth, move and touch as if it stood still. The feet and legs of characters in it stand on its floors. However it moves and turns, a crate asleep on its deck stays asleep and a stack stays standing. What is inside meets only what is in the same enclosure.

| Field | Default | Meaning |
| --- | --- | --- |
| `gravity_from` | around | `around` keeps the gravity the enclosure is in, so a load slides when the deck tilts; `own` uses `gravity`, turned with the enclosure |
| `gravity` | 0 -9.81 0 | its own gravity, in its own axes |
| `felt` | 0 | the share of its own speeding up, braking and turning that is felt inside, from 0 for calm to 1 for as in the real world |
| `size`, `center` | 0 0 0, 0 0 0 | the box that gathers, and its middle from the entity |
| `gathers` | off | takes in what comes into the box and lets go of what leaves it |
| `apart` | off | hides what is inside from rays and other questions that do not name the enclosure |

An enclosure can move in any way: placed by code or a clip, as a child of something that moves, or as a rigid body of its own. A ship that others bump into has a rigid body and a collider for its hull, and children with colliders for its decks. The hull is outside, so it does not push what stands on the decks, and the load does not weigh on the ship. Enclosures can lie inside one another, a cabin in a ship on a planet.

With `gathers` on, dynamic bodies, walkers and throws that come into the box from around it become children of the enclosure, and go back to where it is when they leave by more than 10 cm. They keep their place and their way through the world. A walker stays upright by the gravity on the side it enters. Things held by a joint or a rope, limp characters and children of other entities stay where they are. Each crossing sends an `enclosure_event`, read in the after-tick phase, with `what`, `enclosure` and `entered`.

Velocities of what is inside are as seen from inside: a crate at rest on a moving deck has velocity 0. Walkers inside go up along the enclosure's own y axis and feel only the part of gravity along it.

A ray through the world meets what is in every enclosure at the place it has at that moment, and the answers are in world coordinates. A probe with `within` set looks into that enclosure only.

In 2D, an enclosure with no `size` makes a small world of its own: eight of them at one place hold eight games that never touch each other, each with its own gravity.

Entity, Physics, Enclosure (`enclosure_add id=@...`) makes the selected entity an enclosure that gathers in a box around it; with no `id` the action makes a new one, in 2D with `flat=true`. A selected one is drawn as its box, with an arrow the way its gravity pulls.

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

`cast_2d ( from, direction, distance, out, layers, ignore )` and `cast_3d` take the start, a direction of any length, how far to look, a hit to fill, the layers the ray meets (all by default) and an entity to pass through, such as the one casting. They return whether anything was met; the hit holds the entity (`what`, a tile map's own entity for its tiles), the `point`, the surface's `normal`, the `distance` along the ray and the `surface` kind. Sensors are passed over. A ray sees the world as it is when it is cast, including what the system casting it has just written, and gives the same answer in a replay or after a rewind. All rays of a tick share one search tree, so casting thousands is cheap; it is cheapest in a system that does not write transforms, bodies or colliders between its rays. A system taking `lathe::rays` reads transforms, bodies, colliders, force zones and tile maps, which the schedule orders it by.

## Sweeps, overlaps and nearest points

`lathe::rays` asks the same world with whole shapes. Each call has a 2D twin that takes a `collider_2d`, `vector2` places and an angle in radians.

| Call | Answer |
| --- | --- |
| `sweep_3d ( shape, from, turn, direction, distance, out, layers, ignore )` | The first thing a shape touches as it moves, with how far it got in `distance`. A shape that starts out touching something stops at 0 |
| `touching_3d ( shape, from, turn, hits, most, layers, ignore )` | How many entities the shape overlaps. The first `most` are written to `hits`, each entity once, with `what` and `surface` only |
| `nearest_3d ( from, distance, out, layers, ignore )` | The nearest point on any collider within `distance`. From inside a collider the distance is 0 |
| `water_3d ( from, above, out, layers )` | The surface of the [water](#force-zones) a point is in, or that lies at most `above` meters under it. `point` is on the surface, `normal` its way up, `what` the zone, and `distance` how deep the point is: below 0 when it is above the water |

Where two waters overlap, `water_3d` tells the higher surface. It takes no `seer` and always answers for the present. The flow of the water is the `flow` of the zone it names. A boat that sprays when its bow dips:

```
lathe::hit water;

if ( sight.water_3d ( bow, 0.0f, water ) && water.distance > 0.2f )
	spray ( water.point );
```

The `shape` is a collider like the component: its `shape`, `size`, `radius`, `height` and `center` count, not scaled by any entity.

## Lines through walls

![A shot from the left through a plaster wall, a wooden block and a steel plate into a steel block: green where it enters, blue where it leaves, red inside, and the yellow path gets thinner as the shot loses force until it stops in the last block](../media/passages.png)

`through_3d ( from, direction, distance, passages, most, layers, ignore, seer, moment )` and `through_2d` follow a line through everything on it instead of stopping at the first surface. They return how many colliders it crosses and write the nearest `most` as `lathe::passage`, in the order the line enters them:

| Field | Meaning |
| --- | --- |
| `what` | The entity |
| `enter`, `enter_normal` | Where the line goes in, and that surface's outward normal |
| `leave`, `leave_normal` | Where it comes out |
| `from`, `to` | The same two places as distances along the line; `thickness ( )` is the difference |
| `surface` | The collider's surface kind |
| `starts_inside`, `ends_inside` | The line begins or ends within the collider, so that side has no normal |

A bullet that loses force in what it passes:

```
lathe::passage walls [ 8 ];
int32_t crossed = sight.through_3d ( eye, aim, 100.0f, walls, 8, 0xFFFFFFFFu, shooter );
float force = 1.0f;

for ( int32_t i = 0; i < crossed && i < 8 && force > 0.0f; i++ ) {

	hurt ( walls [ i ].what, force );
	force -= walls [ i ].thickness ( ) * ( walls [ i ].surface == lathe::event_key ( "steel" ) ? 20.0f : 4.0f );

}
```

With a `seer`, a server answers for the world as that player saw it, like `cast_3d_seen_by` ([networking.md](networking.md)).

## Many questions at once

`many ( list, count, hits )` answers an array of `lathe::probe` on all worker threads and writes one hit for each, in the same order. A hit that met nothing has no `what`. A probe has a `kind` (`PROBE_RAY`, `PROBE_SWEEP`, `PROBE_TOUCHING`, `PROBE_NEAREST`), `flat` for the 2D world, `sensors` to meet sensors as well, and the values of the calls above: `from`, `direction`, `distance`, `shape`, `turn`, `layers`, `ignore`, `seer`, `within` (one [enclosure](#enclosures) to look into) and `moment`. The answers are the same as asking one at a time. Probes with a `seer` on a server are answered one by one. `find` and `through` take a single probe.

## Settings and layers

The `physics_settings` resource holds `gravity` (0, -9.81, 0), `gravity_2d` (0, -9.81), `substeps` (4, at most 16), `debris` (1000, the most loose pieces of [broken things](#breaking-things) at once; 0 for no limit) and `layers`, 32 masks: two colliders touch only when bit `b` of `layers [ a ]` and bit `a` of `layers [ b ]` are both set, for `a` and `b` their layers. All bits are set at first, so everything touches everything.

A scene can have gravity of its own, for a level on the moon or a puzzle that pulls sideways. Choose Entity, 3D object, Gravity, or add a `scene_physics` to any entity of the scene:

| Field | At first | Meaning |
| --- | --- | --- |
| `gravity` | 0 -9.81 0 | the pull on 3D bodies, in meters a second squared |
| `gravity_2d` | 0 -9.81 | the pull on 2D bodies and falling grains |
| `substeps` | 0 | how many steps each tick is solved in, at most 16; 0 keeps the number in `physics_settings` |

It is saved in the scene's file and counts from the moment the scene opens until it closes. While it is there it takes the place of `physics_settings`, so code that changes gravity in such a scene changes the component. An [enclosure](#enclosures) with gravity of its own still has the last word inside it. With several in the world, one that code made comes first, then the one of the scene opened first.

![The tumble sample with moon gravity, paused at tick 40: the cone and the drum are still falling, and the inspector shows the scene's gravity of 1.62 down](../media/scene-gravity.png)

Other settings of a scene work the same way: the sky, the fog, the wind and the look of the cameras are components in it, and so are a game's own. Give a level's rules a `[[lathe::component]]`, put it on one entity of each scene, and a system that asks for it has the values of the scene that is open.

A project keeps its layers in its `.lathe` file, and a game starts with them. The **Physics** page of Settings names layers and has a box for every two of them, checked where they touch. A change is used at once while playing, and a body that slept on what it now passes through falls. The inspector shows a collider's `layer` and the `layers` of walkers, throws and zones by those names.

![The Physics page of the Settings view with four named physics layers: ghosts pass through crates and through each other, and bullets pass through bullets](../media/physics-layers.png)

| To | Action |
| --- | --- |
| Name a layer | `layer_name layer=3 name=bullets` |
| Let two layers pass through each other | `layer_touch a=bullets b=3 on=off` |

In the file each named layer is a line: `layer 3 "bullets" apart 3 5` is layer 3, which passes through itself and layer 5.

## 2D bodies

`rigid_body_2d` and `collider_2d` work the same way on `position_2d` and `rotation_2d`, with `velocity` as a `vector2`, `angular_velocity` in radians a second and `collision_2d` events. A `collider_2d` is a box (`size`), a circle (`radius`) a capsule (`radius` and `height`, upright) or an outline of your own (below). 2D bodies run on the same solver as 3D ones, held to the plane z = 0 and turning only about z, in a world of their own: 2D and 3D bodies do not touch each other. A `tile_map_2d` with `solid` on adds its painted tiles to the 2D world as static boxes, merged across runs of cells ([play.md](play.md#tile-maps)).

### Outlines

![The 2D scene view with a traced hill selected: its points lie along the edge of its picture, under cups, rocks and stars that are about to fall](../media/outlines.png)

`shape = outline` takes its shape from an `outline_2d` on the same entity:

| Field | Default | Meaning |
| --- | --- | --- |
| `points` | a unit square | up to 32 corners, in the entity's frame, in either direction |
| `count` | 4 | how many are used |
| `closed` | on | joins the last to the first and fills the inside; off for a line of ground |
| `round` | off | bends the sides into a smooth curve through the points |

A closed outline can have hollows: a cup holds what falls into it. A moving one is split into convex pieces that act as one body. Its sides must not cross; one whose sides do has no collider.

An open outline is ground of any length: a hill, a cave floor, the wall of a level. It holds what is on the left of the direction it is drawn in, so ground drawn from left to right carries what stands on it, and what comes from below passes through. It needs a still or kinematic body. Things slide over the corners of an outline as over one surface, and do not trip on them.

| To | Do this |
| --- | --- |
| Add one | Entity, 2D tools, 2D outline (`outline_add`, `open=true` for ground) |
| Shape it | drag its points in the 2D scene view; drag the middle of a side to add one, Alt+click a point to remove it, hold Ctrl to snap to a quarter unit |
| Edit one point | the rows in the inspector, or `outline_point id=@... index=2 x=1 y=0.5`, with `edit=insert` or `edit=remove` |
| Fit it to a sprite | Entity, 2D tools, Trace sprite outline (`outline_trace id=@...`) |
| Draw it with pictures | `outline_ribbon id=@... edge=grass.png fill=dirt.png` ([play.md](play.md#pictures-along-an-outline)) |

Tracing follows the edge of the sprite's frame where the picture is at least half opaque, around its largest piece and over its holes. `tolerance` is how many pixels the outline may stray, 1.5 at first; it grows until 32 points are enough.

## In the editor

Entity, Physics, Physics body (`body_add id=@... kind=dynamic`) gives the selected entity a rigid body and a collider fitted to what it shows: a box for a cube, a sphere, a cylinder, a cone or a capsule for those, a flat cylinder that also fills the hole for a torus, a thin box for a card, a thin static box for a plane, `model` for a static model and `wrap` for a moving one (`pieces=true` takes `pieces` for either), and a box or a circle for a 2D shape. `kind=part` gives only the collider, as a part of the body above it. A selected collider is drawn as a green outline over the scene view, in 3D and in 2D.

Entity, Physics, Joint (`joint_add id=@... kind=hinge to=@...`) joins the selected entity's body to another, or to the world when `to` is left out, at the entity's center; its anchor and axis are then set in the inspector. A gear is made as an entity of its own, with `id` and `to` naming the entities that carry the two joints. A selected joint is drawn in blue: lines from the bodies to the anchor, and the turn, travel or cone it leaves free, with an arm that shows where it is now.

Entity, Physics, Rope (`rope_add id=@... to=@...`) ties a rope from the selected entity to another, `slack` percent longer than the gap between them, or lets it hang free; with no `id` the action makes one in the air. A selected rope is drawn in green along its middle.

Entity, Physics, Walker (`walker_add id=@...`) makes the selected entity a walker; with no `id` the action makes a new one, shown as a cylinder. Entity, Physics, Thrown object (`thrown_add id=@...`) throws the selected entity as a ball that fits it. A selected walker is drawn as its capsule and a selected throw as the path it will take, both in green.

### The Physics view

![An iron ball breaking through a wall, the outline of every piece drawn over it, and the Physics view below listing the awake bodies by the force on them](../media/show-physics.png)

Profile, Physics (`physics_show`) opens a view that lists what the physics holds: at the tick the game is on while it plays, also after the timeline was moved back, and as the scene stands while it does not. Nothing it reads or draws changes the game.

- **Bodies** lists the bodies under the state they are in: awake, asleep, moved by something else, or still. A click on a state folds it. Each row gives the mass and speed, the sum of the forces that press on the body, how many others it touches, and its group: the bodies that touch or are joined to each other, which are solved together and fall asleep together. The icon has the color Shapes draws that state in, and the bar compares the force with the largest one in the list.
- **Contacts** gives every pair that touches: the force between them, the friction, the number of points and how deep they overlap. A sensor has no force.
- **Joints** gives the force and the torque each joint held in the last tick and, for one with a strength, how much of it that was. The number turns to the warning color over 80 %.

A click on a column's title sorts by it, and another turns the order around. A click on a row selects its entity; on a contact of the selected entity it selects the other side. **Selected only** keeps the rows the selection takes part in.

The names above the list switch what is drawn over the scene view, in 3D and in 2D:

| Name | Draws |
| --- | --- |
| Shapes | Every collider: green awake, blue asleep, orange when something else moves it, gray when still |
| Groups | The same outlines with one color to a group |
| Contacts | Every contact point with an arrow along the force, 10 cm longer each time the force doubles |
| Speeds | A line from each body to where it will be in a tenth of a second |
| Centers | Every center of mass |
| Joints | Each joint from one body's center through its two ends to the other's |
| Boxes | The box each body is looked up by |

| Action | What it does |
| --- | --- |
| `physics_show page= order= down= only=` | Opens the view on `bodies`, `contacts` or `joints`, sorted by a column |
| `physics_draw what= shown=` | Draws a part over the scene view: `shapes`, `groups`, `contacts`, `speeds`, `centers`, `joints`, `boxes` or `all` |
| `physics_read what= id= order= most=` | Gives the same rows as JSON, for one entity with `id` |