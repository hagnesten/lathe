# Navigation

![The scene view paused 120 ticks into the walkers sample: the selected navigation mesh tinted blue over the ground, the platform, the ramp and the block's top, with the four walkers' paths in yellow around the walls](../media/navigation.png)

Lathe builds navigation meshes from a scene's static geometry with its own voxelizer (`src/navigation`), finds paths over them, and walks agents along those paths on the fixed tick. Like physics it is deterministic: the same scene gives the same mesh bytes and the same agent positions on every build and every run, so replays, rewinding and rollback see the game that was played.

## Navigation meshes

An entity with a `nav_mesh_3d` holds one navigation mesh for one size of agent:

| Field | Default | Meaning |
| --- | --- | --- |
| `agent_radius` | 0.4 | meters kept clear of walls and drops |
| `agent_height` | 2 | meters of room an agent needs above the ground |
| `climb` | 0.4 | the highest step an agent walks up or down |
| `slope` | 45 | the steepest ground, in degrees, that is walkable |
| `cell_size` | 0.2 | the size of the voxels, in meters across; heights are measured in half of it. Smaller cells follow shapes more closely and take longer to build |
| `tile_cells` | 64 | the mesh is built in square tiles this many cells across (8 to 1024) |
| `from` | scene | scene builds from the whole scene; children only from the entity and the entities under it; still only from what is marked as [still](editor.md#still-and-moving-entities) |
| `layers` | all | a mask of the collider layers that count |
| `around` | 0 | builds only the ground this near to agents, in meters; 0 builds all of it. See [below](#ground-only-where-it-is-needed) |
| `a_tick` | 4 | how many new tiles are built a tick at most with `around` |
| `built`, `baked` | | written by the engine: a hash of what the mesh was built from, and the mesh itself |

What the mesh is built from:

- every `collider_3d` with no rigid body or a static one, unless it is a sensor or its layer is not in `layers`;
- every `mesh_3d` with neither a rigid body nor a collider, as the shape it shows (a plane as a flat floor, a card not at all), counted as layer 0;
- with `from` at still, only those of them that have a `still`;
- never an entity whose `still` has `paths` off, such as grass and small props;
- never an entity with a `nav_agent_3d`, and never an entity of another scene.

Dynamic and kinematic bodies are left out, so crates that are pushed around and platforms that move do not change the mesh.

The build rasterizes the solids' triangles into columns of voxels, marks the tops that are walkable (gentle enough, with room above, and joined to their neighbors by steps no higher than `climb`), pulls the walkable area back from walls and drops by `agent_radius`, splits it into regions, traces their outlines, and cuts them into convex polygons of up to six sides linked to their neighbors. Each tile is built on its own with a border of extra cells, and the polygons along a tile's edge are joined to those of the next tile.

The engine system `lathe_navigation` runs on each tick. It hashes the settings and everything the mesh is built from, their places, sizes and shapes included, and when the hash differs from `built` it builds again only the tiles that something changed in. Moving a wall rebuilds the tiles it left and the tiles it came to on the next tick; a scene that stands still costs only the hash. The baked mesh is kept in `baked`, a buffer in the world's store, so it is saved with the scene, snapshotted, rewound and replayed with everything else. A mesh baked in the editor is used as it is when the game starts, as long as the scene has not changed since.

### Ground only where it is needed

In a large or endless world, set `around` on the `nav_mesh_3d` to the meters of ground that agents need around them, such as 40. Only the tiles that near to an agent are built then, a few a tick (`a_tick`), and the tiles they stand on at once. Tiles that no agent is near to anymore are dropped a little later, so an agent that walks back and forth over a tile's edge builds nothing twice. The mesh is then not limited in size, and nothing has to be baked before the game starts.

An agent whose target lies beyond that ground walks straight toward it as far as the ground reaches, and plans on as more is built. It knows only what is built: a wall longer than `around` can stop it, and it is `blocked` there. Lead agents with far targets along points of a road, or give the mesh more room. `around` reaches at most 16 tiles.

## Agents

An entity with a `nav_agent_3d` walks a navigation mesh. Its `position` is where it stands, its feet `lift` meters below:

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | 0 0 0 | where to go, in world space |
| `going` | off | on walks to the target; off slows to a stop where it is |
| `face` | on | turns `rotation` about y to face the way it walks |
| `speed` | 3.5 | meters a second at most |
| `acceleration` | 8 | meters a second per second, speeding up and slowing down; 0 walks at full speed at once |
| `radius`, `height` | 0.4, 2 | the agent's size, for keeping agents apart and for choosing its mesh |
| `stopping` | 0.1 | how far short of the target it stops |
| `lift` | 0 | how far above its feet the entity's position is, such as half the height of a model standing on its middle |
| `ahead` | 0 | how many seconds ahead it looks to walk around other agents, up to 5; 0 only keeps them apart |
| `room` | 0.1 | the room it leaves between itself and agents it walks around |
| `state` | idle | idle, moving, arrived or blocked |
| `mesh` | none | the `nav_mesh_3d` entity to walk; none walks the one that suits its size |
| `corner`, `velocity`, `planned`, `path` | | written by the engine: the corner it walks to next, how it moved on the last tick, the target its path was planned for, and the path's corners |

For agents of several sizes, such as mice, people and ogres, give the scene a `nav_mesh_3d` for each size, all on entities of their own. An agent without a `mesh` takes the narrowest one that has room for its `radius` and `height`, so an ogre goes around by the gate where a mouse takes the hole. When none has room it takes the widest.

Game code sets `target` and `going`; the engine does the rest. On the first tick after `target` changes, after the mesh is rebuilt, or after an idle agent is sent off, the agent plans a path: an A* search over the polygons, weighing each by the cost of its area, then pulled tight through the openings between polygons so it hugs corners instead of zigzagging through their middles. A target off the mesh is taken to the nearest point of the mesh within 4 meters across and `agent_height` up or down; with none, or with no way there, the agent is `blocked` and stays where it is. A moving agent speeds up and slows down by `acceleration`, never faster than `speed`, follows the ground's height, and is `arrived` when it stands `stopping` meters short of the end.

A target farther than four tiles away is walked to in steps. The mesh knows which parts of it join, so the agent first finds its way through those, which is quick at any size of world, and plans exactly only for the next three tiles or so. `more` is then on and `path` ends on the way. It plans the next stretch before it gets there and never slows down for it. Planning therefore costs about as much for a target across the world as for one across the street, and finding that no way leads there costs little too.

Agents that overlap are pushed apart, the one walking giving way to the one standing, and two walking into each other both step to their right. Agents sent to the same place settle around it and count as arrived rather than pushing at each other.

With `ahead` at 1 or 2 seconds an agent also sees who it is about to meet and steps aside early, so crowds pass through each other without bumping. Two that both look ahead share the way around, one that meets somebody standing or not looking takes all of it, and two that come straight at each other both keep right. An agent only looks at those near enough to matter, so large crowds can use it; agents of a group standing at their shared goal are not walked around.

An agent under a parent keeps its `position` in the parent's frame. Agents are not physics bodies: give an agent no `rigid_body_3d`.

```
struct [[lathe::component]] guard {

	lathe::vector3 first;
	lathe::vector3 second;
	bool back = false;

};

[[lathe::system ( tick )]]
void patrol ( lathe::query < lathe::nav_agent_3d&, guard& > guards );

void game::patrol ( lathe::query < lathe::nav_agent_3d&, guard& > guards ) {

	for ( auto [ agent, who ] : guards ) {

		if ( agent.going && agent.state != lathe::NAV_AGENT_ARRIVED )
			continue;

		agent.target = who.back ? who.first : who.second;
		agent.going = true;
		who.back = !who.back;

	}

}
```

## Flying

An entity with a `nav_flyer_3d` flies to a target through the air, for birds, drones, ghosts and fish. It needs no navigation mesh and nothing baked: it asks physics about the colliders between it and the target, so doors that open and walls that fall count at once.

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | 0 0 0 | where to go, in world space |
| `going` | off | on flies to the target; off slows to a stop |
| `face` | on | turns the entity about y the way it flies |
| `speed` | 6 | meters a second at most |
| `acceleration` | 12 | meters a second per second, also when turning; 0 turns and stops at once |
| `radius` | 0.4 | the room it needs around it |
| `stopping` | 0.1 | how far short of the target it stops |
| `cell` | 1 | how far apart the points are that it looks for a way through. Smaller finds narrower gaps and costs more |
| `reach` | 20 | how far out of the straight way it looks for one |
| `layers` | all | the collider layers it flies around |
| `state` | idle | idle, moving, arrived or blocked |
| `corner`, `wait`, `velocity`, `planned`, `path` | | written by the engine |

With nothing in between it flies straight. Otherwise it searches the air in steps of `cell`, checks every step with a ball of its `radius`, and pulls the way it finds tight. Four times a second it looks whether the way to the next corner is still free and plans again when it is not. When there is no way, or none within 6,000 looks, it is `blocked` and tries again each second. At most four flyers plan on one tick, by scene id; the others wait their turn.

It slows down for corners, slides along what it touches, and flyers push each other apart when they come within half again their radii. Like agents, a flyer has no `rigid_body_3d` of its own. Its path shows in yellow when it is selected while the game plays. [Minds](minds.md) send flyers with the same steps as agents.

## Areas and links

A `nav_area_3d` marks part of the mesh: the box of `size` meters about its entity, turned and scaled with it. The mesh is split along the box's outline, and the ground inside costs `cost` times as much to cross (2 by default), so paths go around mud or water when the way around is short enough; with `blocked` on the ground inside is taken out of the mesh altogether.

### Ground for some and not for others

`kind` on a `nav_area_3d` says what kind of ground it is, a number from 0 to 15 that the game gives a meaning: 1 for water, 2 for a road, 3 for the guards' rooms. Ground outside every area is kind 0. An agent with a `nav_costs_3d` weighs the kinds for itself. Each of its 16 `costs` multiplies what the ground of that kind costs everyone, and 0 closes it to this agent:

```cpp
enum : int32_t {

	WATER = 1,
	ROAD = 2

};

lathe::nav_costs_3d duck;

duck.set ( WATER, 0.5f );
duck.close ( ROAD );
```

So one mesh serves ducks that swim and people that walk around. An agent plans again when its costs change, and one that stands on ground that is closed to it may still leave it. [Minds](minds.md) leave out places their character's costs close off.

### Links

A `nav_link_3d` joins two places the mesh does not: its entity's position and `end`, an offset in the entity's own frame (2 meters ahead by default). Each end is fastened to the nearest point of the mesh. Agents cross a link at `cost` times its length; with `both_ways` off they cross it only from the entity's end. `way` says how: `walk` in a straight line (the default), `jump` in an arc, `drop` over the edge and down, faster the deeper they fall, and `climb` up the wall at half their speed and over the edge. A drop that is crossed from below is a climb.

### Jumps, drops and climbs it finds by itself

A `nav_leaps_3d` beside a `nav_mesh_3d` looks for such places at the edges of the mesh whenever it is baked. It has up to four `kinds`; the first two are set to jumps and drops, and `walk` in `way` switches one off:

| Field | Meaning |
| --- | --- |
| `way` | `jump`, `drop` or `climb` |
| `across` | how far it goes over the ground at most, beyond the agent's own width: the widest gap of a jump, and how far from the wall a drop lands |
| `up`, `down` | how far up and down it goes at most. A drop uses only `down` and a climb only `up` |
| `every` | how far apart it looks for them along an edge (1) |
| `cost` | how many times its length it costs to cross, so 3 takes it only when it saves a long walk |

A place counts when an agent with the mesh's size gets through without touching anything, and when walking there would be at least twice as far. Two kinds of the same `way`, such as a short hop at `cost` 1 and a long leap at 4, make agents take the long one only when it pays.

An agent's `leap` says how it is crossing a link right now, for the animation, and is `walk` on the ground. It finishes a jump it has begun, whatever its target does meanwhile. `leaps` of a [`nav_costs_3d`](#ground-for-some-and-not-for-others) weighs the four kinds for one agent, and 0 is for one that cannot do it: goblins climb, knights take the stairs.

When something changes, only the edges near the tiles that were built again are looked at again. Baking takes longer the more edges there are; a larger `every` and shorter reaches cost less. The scene view draws each as an orange line the way it is crossed.

## Questions from game code

A `lathe::ways` parameter answers questions about the ground from any system, with no agent walking:

```cpp
void pick_door ( lathe::query < lathe::entity, guard&, const lathe::position& > guards, lathe::query < const door&, const lathe::position& > doors, lathe::ways ways ) {

	for ( auto [ who, self, at ] : guards ) {

		float best = 1000000.0f;

		for ( auto [ one, spot ] : doors ) {

			float far = ways.length ( at.value.single ( ), spot.value.single ( ), who );

			if ( far >= 0.0f && far < best )
				best = far;

		}

		self.away = best;

	}

}
```

| Call | Answer |
| --- | --- |
| `nearest ( point, out, who )` | the nearest ground within 4 m to the side |
| `length ( from, to, who )` | meters to walk, below 0 when no way leads there |
| `find ( from, to, corners, most, who )` | the corners of the way, both ends included |
| `clear ( from, to, stopped, who )` | whether one can walk straight there, and where it ends |
| `many ( list, count, out )` | any mix of these for a whole list of `way_ask`, spread over several threads |

`who` is an entity with a `nav_agent_3d`: its size, its `mesh` and its `nav_costs_3d` count. Without one, a mesh for a person is used. Systems with this parameter only read, so many of them run at the same time. The answers are the same on every machine and with any number of threads. A whole way is found exactly here, not in steps, so keep far ones out of every tick; that no way leads there is found quickly.

## In the editor

Entity and Navigation mesh (`navigation_create`) makes an entity named Navigation mesh with a `nav_mesh_3d` and bakes it at once, as one step. Entity and Bake navigation (`navigation_bake [id=@...]`) bakes one mesh again, or every mesh in the scene, also as one step, so a scene that was changed shows its new mesh before it is played; a game bakes a stale mesh on its first tick anyway.

When a `nav_mesh_3d` is selected, the 3D scene view tints its polygons blue, outlines its edges (brighter where the mesh ends), draws its links as orange arcs, and draws in yellow the path of every agent that walks it. When an agent is selected its path is drawn on its own. Before Play, an agent with `going` on shows the path it would take.

The scene in the picture above holds walls, a block, a platform with a ramp up to it and four walkers sent across it.

## Tile maps

![A runner in a maze of tiles, with a yellow line along the rest of its way to a coin](../media/tile-paths.png)

An entity with a `nav_agent_2d` walks a `tile_map_2d`, with no mesh to bake. On a map with `solid` on, the open cells are the ground, along with tiles the map's rules mark as open. On any other map the cells that hold a tile are the ground.

| Field | Default | Meaning |
| --- | --- | --- |
| `target` | 0 0 | where to go, in world space |
| `going` | off | on walks to the target; off stops where it is |
| `face` | off | turns the entity so its right side points the way it walks |
| `diagonal` | on | also steps from corner to corner on square and diamond maps |
| `speed` | 4 | units a second at most |
| `acceleration` | 0 | units a second per second; 0 walks at full speed at once |
| `stopping` | 0.05 | how far short of the target it stops |
| `state` | idle | idle, moving, arrived or blocked |
| `map` | none | the `tile_map_2d` entity to walk; none walks the first solid one, by scene id. A map that is not solid has to be named |
| `corner`, `velocity`, `planned`, `seen`, `path` | | written by the engine: the point it walks to next, how it moved on the last tick, the target its path was planned for, a hash of the map it was planned on, and the path's points |

The path is the shortest one from cell to cell on square, diamond and both hexagonal grids. A diagonal step is taken only when both cells beside it are open, so an agent never cuts a wall's corner. The path is planned again when the target or the map changes, so a door that opens or a wall that is built is followed on the next tick. An agent whose target cannot be reached walks to the open cell nearest to it and is `blocked` there. A target off the map blocks it at once.

Agents walk through the middles of cells and do not push each other apart. Select one in the 2D scene view to see the rest of its path in yellow.

## Grids

`src/navigation/finding` also holds paths for tile games, used from engine code: `grids` finds 8-way paths on a grid of cell costs without cutting corners past blocked cells, and `flows` fills a flow field toward a goal so any number of units can each read their next step.

## Cost

A 100 by 100 meter scene with 50 boxes bakes in about 60 ms, and 500 agents walking it take about 0.5 ms a tick, on one core of a Ryzen 7 5800X (`navigating_builds_and_steps_within_budget` holds them under 300 ms and 4 ms).