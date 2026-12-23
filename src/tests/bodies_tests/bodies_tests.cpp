#include "tests/bodies_tests/bodies_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/probing/probing.h"
#include "play/tiling/tiling.h"
#include "workshop/actions/actions.h"
#include "workshop/views/space/space.h"
#include "world/cells/cells.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/layouts/listing/listing.h"
#include "world/snapshots/snapshots.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"
#include "sdk/lathe/lathe.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "os/time/clock/clock.h"
#include "os/process/console/console.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

void tests::bodies_bench_start ( bodies_bench& bench ) {

	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };

	world::world_start ( bench.game );
	bench.plan = world::schedule ( );
	play::bodies_add ( bench.plan, &bench.game.types );
	world::schedule_build ( bench.plan );
	stock::bytes_copy ( world::resource_add ( bench.game, bench.game.types.tick ), step, 16 );

}

world::entity tests::bodies_solid ( world::world& game, double x, double y, double z, uint32_t shape, bool moving ) {

	world::entity one = world::world_create ( game );
	const double at [ 3 ] = { x, y, z };
	lathe::collider_3d collider;

	collider.shape = shape;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_3d ), &collider, sizeof ( collider ) );

	if ( moving ) {

		lathe::rigid_body_3d body;

		stock::bytes_copy ( world::world_add ( game, one, game.types.rigid_body_3d ), &body, sizeof ( body ) );

	}

	return one;

}

world::entity tests::bodies_flat ( world::world& game, double x, double y, uint32_t shape, bool moving ) {

	world::entity one = world::world_create ( game );
	const double at [ 2 ] = { x, y };
	lathe::collider_2d collider;

	collider.shape = shape;
	stock::bytes_copy ( world::world_add ( game, one, game.types.position_2d ), at, 16 );
	stock::bytes_copy ( world::world_add ( game, one, game.types.collider_2d ), &collider, sizeof ( collider ) );

	if ( moving ) {

		lathe::rigid_body_2d body;

		stock::bytes_copy ( world::world_add ( game, one, game.types.rigid_body_2d ), &body, sizeof ( body ) );

	}

	return one;

}

void tests::bodies_size ( world::world& game, world::entity one, float x, float y, float z ) {

	const float size [ 3 ] = { x, y, z };

	stock::bytes_copy ( world::world_add ( game, one, game.types.scale ), size, 12 );

}

void tests::bodies_run ( bodies_bench& bench, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ ) {

		lathe::tick now;

		world::schedule_tick ( bench.plan, bench.game, nullptr );
		world::cells_resource ( bench.game, bench.game.types.tick, now );
		now.number++;
		stock::bytes_copy ( world::resource_write ( bench.game, bench.game.types.tick ), &now, sizeof ( now ) );

	}

}

stock::vector3d tests::bodies_where ( const world::world& game, world::entity one ) {

	stock::vector3d at;
	const uint8_t* cell = world::world_read ( game, one, game.types.position );

	if ( cell )
		stock::bytes_copy ( &at, cell, 24 );

	return at;

}

uint64_t tests::bodies_hash ( const world::world& game ) {

	uint64_t hash = 0;
	const int32_t kinds [ 6 ] = { game.types.position, game.types.rotation, game.types.rigid_body_3d, game.types.position_2d, game.types.rotation_2d, game.types.rigid_body_2d };

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) )
			continue;

		for ( int32_t kind : kinds ) {

			const world::type_record* record = world::types_at ( game.types, kind );
			const uint8_t* cell = world::world_read ( game, one, kind );

			if ( record && cell )
				hash = stock::hash_bytes ( cell, record->size, hash );

		}

	}

	const uint8_t* state = world::resource_read ( game, game.types.physics_state );

	for ( int32_t slot = 0; state && slot < 2; slot++ ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, state + slot * 8, 8 );

		const uint8_t* bytes = world::store_bytes ( game.data, handle );

		if ( bytes )
			hash = stock::hash_bytes ( bytes, world::store_size ( game.data, handle ), hash );

	}

	return hash;

}

void tests::bodies_scene ( bodies_bench& bench ) {

	world::world& game = bench.game;

	bodies_bench_start ( bench );
	bodies_size ( game, bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 30.0f, 1.0f, 30.0f );

	for ( int32_t i = 0; i < 3; i++ )
		bodies_solid ( game, 0.05 * i, 0.5 + 1.0 * i, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_solid ( game, 3.0, 2.0, 0.2, TYPES_COLLIDER_SPHERE, true );

	world::entity pill = bodies_solid ( game, -3.0, 3.0, 0.0, TYPES_COLLIDER_CAPSULE, true );
	float tall = 2.0f;

	stock::bytes_copy ( world::world_write ( game, pill, game.types.collider_3d ) + 20, &tall, 4 );

	world::entity drum = bodies_solid ( game, 0.0, 4.0, 3.0, TYPES_COLLIDER_CYLINDER, true );
	stock::quaternion tilt = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 0.4f );

	stock::bytes_copy ( world::world_add ( game, drum, game.types.rotation ), &tilt, 16 );
	bodies_solid ( game, 2.0, 5.0, 3.0, TYPES_COLLIDER_CONE, true );

	world::entity floor = bodies_flat ( game, 0.0, -10.5, 0, false );
	const float wide [ 2 ] = { 20.0f, 1.0f };

	stock::bytes_copy ( world::world_add ( game, floor, game.types.scale_2d ), wide, 8 );
	bodies_flat ( game, 0.0, -8.0, 1, true );
	bodies_flat ( game, 0.4, -6.0, 0, true );

}

void tests::bodies_types_name_every_byte ( check& report ) {

	const world::type_slot slots [ 15 ] = { &world::type_registry::rigid_body_3d, &world::type_registry::collider_3d, &world::type_registry::rigid_body_2d, &world::type_registry::collider_2d, &world::type_registry::collision_3d, &world::type_registry::collision_2d, &world::type_registry::joint_3d, &world::type_registry::joint_2d, &world::type_registry::joint_axes_3d, &world::type_registry::joint_pose_3d, &world::type_registry::joint_break, &world::type_registry::walker, &world::type_registry::walker_event, &world::type_registry::thrown, &world::type_registry::thrown_event };

	for ( const world::type_slot& slot : slots ) {

		const world::type_row* found = nullptr;

		for ( int32_t i = 0; i < world::listing_count; i++ )
			if ( world::listing_rows [ i ].slot == slot )
				found = &world::listing_rows [ i ];

		if ( !report.expect ( found, "the type is listed" ) )
			continue;

		int32_t end = 0;

		for ( int32_t f = 0; f < found->count && found->fields [ f ].offset == end; f++ )
			end += found->fields [ f ].size;

		report.same ( end, found->size, stock::writer ( ).add ( found->name ).add ( " has a member at every byte, so none holds what was on the stack" ).get ( ) );

	}

}

void tests::bodies_types_match_the_sdk ( check& report ) {

	world::world game;

	world::world_start ( game );

	lathe::rigid_body_3d body_3d;
	lathe::collider_3d collider_3d;
	lathe::rigid_body_2d body_2d;
	lathe::collider_2d collider_2d;
	lathe::collision_3d hit_3d;
	lathe::collision_2d hit_2d;
	lathe::physics_settings settings;
	const int32_t types [ 7 ] = { game.types.rigid_body_3d, game.types.collider_3d, game.types.rigid_body_2d, game.types.collider_2d, game.types.collision_3d, game.types.collision_2d, game.types.physics_settings };
	const void* looks [ 7 ] = { &body_3d, &collider_3d, &body_2d, &collider_2d, &hit_3d, &hit_2d, &settings };
	const int32_t sizes [ 7 ] = { sizeof ( body_3d ), sizeof ( collider_3d ), sizeof ( body_2d ), sizeof ( collider_2d ), sizeof ( hit_3d ), sizeof ( hit_2d ), sizeof ( settings ) };
	const int32_t used [ 7 ] = { __builtin_offsetof ( lathe::rigid_body_3d, lock_rotation ) + 1, __builtin_offsetof ( lathe::collider_3d, sensor ) + 1, __builtin_offsetof ( lathe::rigid_body_2d, lock_rotation ) + 1, __builtin_offsetof ( lathe::collider_2d, sensor ) + 1, __builtin_offsetof ( lathe::collision_3d, sensor ) + 1, __builtin_offsetof ( lathe::collision_2d, sensor ) + 1, sizeof ( settings ) };
	bool sized = true;
	bool defaulted = true;

	for ( int32_t t = 0; t < 7; t++ ) {

		const world::type_record* record = world::types_at ( game.types, types [ t ] );

		sized = sized && record && record->size == sizes [ t ];
		defaulted = defaulted && record && stock::bytes_equal ( record->defaults.data ( ), looks [ t ], used [ t ] );

	}

	report.expect ( sized, "the bodies, colliders, collision events and physics settings have the SDK's layout" );
	report.expect ( defaulted, "and the SDK's defaults: a one kilogram dynamic body, a one meter box collider with friction 0.6, and gravity of 9.81 down" );
	report.expect ( __builtin_offsetof ( lathe::rigid_body_3d, velocity ) == 20 && __builtin_offsetof ( lathe::collider_3d, center ) == 24 && __builtin_offsetof ( lathe::collision_3d, normal ) == 28 && __builtin_offsetof ( lathe::physics_settings, layers ) == 32, "with every field where the engine reads it" );

	const world::type_record* state = world::types_at ( game.types, game.types.physics_state );

	report.expect ( state && state->role == world::type_role::RESOURCE && state->holds_handles, "the contacts between ticks are kept in a world resource" );

}

void tests::bodies_fall_and_rest_on_colliders ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity ground = bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity crate = bodies_solid ( game, 0.0, 3.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity ball = bodies_solid ( game, 3.0, 2.0, 0.0, TYPES_COLLIDER_SPHERE, true );
	world::entity drum = bodies_solid ( game, -3.0, 2.0, 0.0, TYPES_COLLIDER_CYLINDER, true );

	bodies_size ( game, ground, 20.0f, 1.0f, 20.0f );

	int32_t system = world::schedule_find ( bench.plan, BODIES_SYSTEM );

	report.expect ( system >= 0 && bench.plan.systems [ system ].when == world::phase::TICK && bench.plan.systems [ system ].writes.has ( game.types.position ) && bench.plan.systems [ system ].reads.has ( game.types.collider_3d ), "physics is one engine system on the tick that says what it reads and writes" );
	bodies_run ( bench, 180 );

	stock::vector3d at_crate = bodies_where ( game, crate );
	stock::vector3d at_ball = bodies_where ( game, ball );
	stock::vector3d at_drum = bodies_where ( game, drum );
	stock::writer line;

	line.add ( "a box, a ball and a cylinder fall and rest on a static collider, at " ).real ( at_crate.y ).letter ( ' ' ).real ( at_ball.y ).letter ( ' ' ).real ( at_drum.y );
	report.expect ( stock::abs ( at_crate.y - 0.5 ) < 0.02 && stock::abs ( at_ball.y - 0.5 ) < 0.02 && stock::abs ( at_drum.y - 0.5 ) < 0.02, line.get ( ) );
	report.expect ( stock::abs ( at_crate.x ) < 0.01 && stock::abs ( at_crate.z ) < 0.01, "the box lands straight below where it started" );
	report.expect ( world::world_has ( game, crate, game.types.rotation ), "a body gains a rotation when it has none" );

	bodies_run ( bench, 120 );

	lathe::rigid_body_3d body;

	stock::bytes_copy ( &body, world::world_read ( game, crate, game.types.rigid_body_3d ), sizeof ( body ) );
	report.expect ( body.asleep && body.velocity.y == 0.0f, "and falls asleep once it rests, as its component says" );
	report.expect ( stock::abs ( bodies_where ( game, ground ).y + 0.5 ) < 1.0e-9, "a collider with no body never moves" );

}

void tests::bodies_of_two_surface_kinds_slide_and_bounce_apart ( check& report ) {

	const char* const names [ 2 ] = { "ice", "rubber" };
	const float frictions [ 2 ] = { 0.2f, 0.8f };
	const float bounces [ 2 ] = { 0.3f, 0.8f };
	const float slides [ 2 ] = { 2.579f, 1.289f };
	const float rises [ 2 ] = { 0.18f, 1.28f };

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		bodies_bench bench;
		lathe::probe ray;
		lathe::hit met;

		bodies_bench_start ( bench );

		world::world& game = bench.game;
		world::entity floor = bodies_solid ( game, 0.0, -0.5, 0.0, lathe::COLLIDER_BOX, false );
		world::entity crate = bodies_solid ( game, 0.0, 0.5, 0.0, lathe::COLLIDER_BOX, true );
		world::entity ball = bodies_solid ( game, 0.0, 2.5, 5.0, lathe::COLLIDER_SPHERE, true );
		const world::entity both [ 2 ] = { crate, ball };
		double highest = 0.0;
		bool landed = false;

		bodies_size ( game, floor, 40.0f, 1.0f, 40.0f );
		world::cells_edit < lathe::collider_3d > ( game, floor, game.types.collider_3d )->friction = 0.5f;
		world::cells_edit < lathe::rigid_body_3d > ( game, crate, game.types.rigid_body_3d )->velocity.x = 4.0f;

		for ( world::entity one : both ) {

			lathe::collider_3d* made = world::cells_edit < lathe::collider_3d > ( game, one, game.types.collider_3d );
			world::store_handle name;

			stock::bytes_copy ( &name, &made->surface, 8 );
			world::store_text_set ( game.data, name, names [ kind ] );
			stock::bytes_copy ( &made->surface, &name, 8 );
			made->friction = frictions [ kind ];
			made->bounce = one == ball ? bounces [ kind ] : 0.0f;

		}

		for ( int32_t t = 0; t < 120; t++ ) {

			double before = bodies_where ( game, ball ).y;

			bodies_run ( bench, 1 );

			double now = bodies_where ( game, ball ).y;

			if ( now > before )
				landed = true;

			if ( landed && t < 80 )
				highest = stock::max ( highest, now );

		}

		stock::writer slid;
		stock::writer rose;
		float along = static_cast < float > ( bodies_where ( game, crate ).x );
		float up = static_cast < float > ( highest ) - 0.5f;

		slid.add ( names [ kind ] ).add ( " sent off at 4 m/s slides v squared over 2 mu g, " ).fixed ( slides [ kind ], 3 ).add ( " m, got " ).fixed ( along, 3 );
		rose.add ( names [ kind ] ).add ( " dropped 2 m rises the square of its bounce times that, " ).fixed ( rises [ kind ], 3 ).add ( " m, got " ).fixed ( up, 3 );
		report.expect ( stock::abs ( along - slides [ kind ] ) < 0.05f, slid.get ( ) );
		report.expect ( stock::abs ( up - rises [ kind ] ) < 0.05f, rose.get ( ) );
		ray.from = { along, 5.0f, 0.0f };
		ray.direction = { 0.0f, -1.0f, 0.0f };
		ray.distance = 10.0f;
		report.expect ( play::probing_run ( game, ray, &met, nullptr, 1 ) == 1 && met.surface == lathe::event_key ( names [ kind ] ), "and a ray that meets it is told what it is made of" );

	}

}

void tests::bodies_collisions_reach_game_code_as_events ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );

	world::entity ground = bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false );
	world::entity crate = bodies_solid ( game, 0.0, 1.5, 0.0, TYPES_COLLIDER_BOX, true );
	lathe::collision_3d seen;
	bool found = false;

	bodies_size ( game, ground, 10.0f, 1.0f, 10.0f );

	for ( int32_t tick = 0; tick < 60 && !found; tick++ ) {

		bodies_run ( bench, 1 );

		int32_t count = 0;
		const uint8_t* events = world::events_read ( game, game.types.collision_3d, count );

		if ( count > 0 ) {

			stock::bytes_copy ( &seen, events, sizeof ( seen ) );
			found = true;

		}

	}

	report.expect ( found, "a box landing on the ground sends a collision event game code can read after the tick" );
	report.expect ( found && seen.a == lathe::entity { ground.index, ground.generation } && seen.b == lathe::entity { crate.index, crate.generation } && seen.kind == lathe::COLLISION_BEGIN, "naming the ground and the box, as a beginning" );
	report.expect ( found && stock::abs ( seen.normal.y - 1.0f ) < 1.0e-3f && seen.speed > 2.0f && stock::abs ( seen.point.y ) < 0.05f, "with the normal from the ground to the box, the landing speed and the point where they meet" );

}

void tests::bodies_follow_their_components ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );
	bodies_size ( game, bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 10.0f, 1.0f, 10.0f );

	world::entity crate = bodies_solid ( game, 0.0, 3.0, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_run ( bench, 10 );

	double falling = bodies_where ( game, crate ).y;

	report.expect ( falling < 2.9, "a body falls while it has a rigid body" );

	world::world_remove ( game, crate, game.types.rigid_body_3d );
	bodies_run ( bench, 30 );
	report.expect ( bodies_where ( game, crate ).y == falling, "and stops dead as a static collider once the rigid body is removed" );

	lathe::rigid_body_3d body;

	stock::bytes_copy ( world::world_add ( game, crate, game.types.rigid_body_3d ), &body, sizeof ( body ) );
	bodies_run ( bench, 120 );
	report.expect ( stock::abs ( bodies_where ( game, crate ).y - 0.5 ) < 0.02, "a rigid body added again makes it fall to the ground" );

	world::world_remove ( game, crate, game.types.collider_3d );
	bodies_run ( bench, 60 );
	report.expect ( bodies_where ( game, crate ).y < -1.0, "a body with no collider falls through everything" );

	world::world_remove ( game, crate, game.types.rigid_body_3d );

	double gone = bodies_where ( game, crate ).y;

	bodies_run ( bench, 10 );
	report.expect ( bodies_where ( game, crate ).y == gone, "and with neither it is left alone" );

}

void tests::bodies_rewind_replays_the_same_bits ( check& report ) {

	bodies_bench first;
	bodies_bench second;
	world::snapshot mark;

	bodies_scene ( first );
	bodies_scene ( second );
	bodies_run ( first, 30 );
	world::snapshot_take ( first.game, mark );
	bodies_run ( first, 60 );

	uint64_t ran = world::snapshot_hash ( first.game );

	report.expect ( world::snapshot_restore ( first.game, mark ), "the world rewinds to a snapshot" );
	bodies_run ( first, 60 );

	uint64_t again = world::snapshot_hash ( first.game );

	bodies_run ( second, 90 );
	report.expect ( ran == again, "running the same ticks again after a rewind gives the same bits, contacts and sleep included" );
	report.expect ( ran == world::snapshot_hash ( second.game ), "and so does running a fresh copy of the scene straight through" );

}

void tests::bodies_scene_ends_in_fixed_bits ( check& report ) {

	bodies_bench bench;
	stock::writer line;

	bodies_scene ( bench );
	bodies_run ( bench, 240 );

	uint64_t hash = bodies_hash ( bench.game );

	line.add ( "a scene of boxes, a ball, a capsule, a cylinder, a cone and 2D bodies run 240 ticks ends in the bits this test fixes for every system and build, got 0x" ).hex ( hash, 16 );
	report.expect ( hash == BODIES_SCENE_HASH, line.get ( ) );

}

void tests::bodies_planar_bodies_fall_in_their_plane ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	const float wide [ 2 ] = { 20.0f, 1.0f };
	const float tilt = 0.3f;

	bodies_bench_start ( bench );

	world::entity floor = bodies_flat ( game, 0.0, -0.5, lathe::COLLIDER_2D_BOX, false );
	world::entity disc = bodies_flat ( game, 0.0, 3.0, lathe::COLLIDER_2D_CIRCLE, true );
	world::entity tile = bodies_flat ( game, 2.0, 3.0, lathe::COLLIDER_2D_BOX, true );

	stock::bytes_copy ( world::world_add ( game, floor, game.types.scale_2d ), wide, 8 );
	stock::bytes_copy ( world::world_add ( game, tile, game.types.rotation_2d ), &tilt, 4 );
	bodies_run ( bench, 150 );

	double disc_at [ 2 ] = { };
	double tile_at [ 2 ] = { };
	float angle = 0.0f;

	stock::bytes_copy ( disc_at, world::world_read ( game, disc, game.types.position_2d ), 16 );
	stock::bytes_copy ( tile_at, world::world_read ( game, tile, game.types.position_2d ), 16 );
	stock::bytes_copy ( &angle, world::world_read ( game, tile, game.types.rotation_2d ), 4 );

	float quarter = 0.5f * stock::pi_float;
	float flat = angle - stock::round ( angle / quarter ) * quarter;
	stock::writer line;

	line.add ( "a 2D circle and a tilted 2D box fall onto a 2D floor and rest on it, at " ).real ( disc_at [ 1 ] ).letter ( ' ' ).real ( tile_at [ 1 ] ).add ( " turned " ).real ( angle );
	report.expect ( stock::abs ( disc_at [ 1 ] - 0.5 ) < 0.02 && stock::abs ( tile_at [ 1 ] - 0.5 ) < 0.02 && stock::abs ( flat ) < 0.02f, line.get ( ) );
	report.expect ( world::world_has ( game, disc, game.types.rotation_2d ) && !world::world_has ( game, disc, game.types.position ), "2D bodies keep to 2D transforms" );

}

void tests::bodies_rays_find_the_nearest_collider ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	const float wide [ 2 ] = { 20.0f, 1.0f };

	bodies_bench_start ( bench );

	world::entity floor = bodies_flat ( game, 0.0, -0.5, lathe::COLLIDER_2D_BOX, false );
	world::entity ground = world::world_create ( game );
	world::entity cube = bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, false );
	lathe::tile_map_2d map;
	const double ground_at [ 3 ] = { -10.0, -6.0, 0.0 };

	stock::bytes_copy ( world::world_add ( game, floor, game.types.scale_2d ), wide, 8 );
	map.width = 20;
	map.height = 1;
	map.solid = true;
	stock::bytes_copy ( world::world_add ( game, ground, game.types.position ), ground_at, 24 );
	stock::bytes_copy ( world::world_add ( game, ground, game.types.tile_map_2d ), &map, sizeof ( lathe::tile_map_2d ) );

	for ( int32_t x = 0; x < 20; x++ )
		play::tiling_set ( game, ground, x, 0, 1 );

	const float from [ 3 ] = { 0.0f, 5.0f, 0.0f };
	const float down [ 3 ] = { 0.0f, -2.0f, 0.0f };
	lathe::hit found;
	world::entity what;

	bool hit = play::bodies_ray ( game, true, from, down, 20.0f, 0xFFFFFFFFu, world::entity ( ), found );

	stock::bytes_copy ( &what, &found.what, 8 );
	report.expect ( hit && what == floor && stock::abs ( found.point.y ) < 0.001f && stock::abs ( found.normal.y - 1.0f ) < 0.001f && stock::abs ( found.distance - 5.0f ) < 0.001f, "a 2D ray down from above meets the floor's top, five units on, facing up; the direction need not be one long" );

	hit = play::bodies_ray ( game, true, from, down, 20.0f, 0xFFFFFFFFu, floor, found );
	stock::bytes_copy ( &what, &found.what, 8 );
	report.expect ( hit && what == ground && stock::abs ( found.point.y + 5.0f ) < 0.001f, "ignoring the floor, it meets the solid tile map under it, named by the map's entity" );
	report.expect ( !play::bodies_ray ( game, true, from, down, 20.0f, 0xFFFFFFFEu, world::entity ( ), found ) && !play::bodies_ray ( game, true, from, down, 4.0f, 0xFFFFFFFFu, world::entity ( ), found ), "a mask without their layer, or a ray too short, meets nothing" );

	const float side [ 3 ] = { 5.0f, 0.0f, 0.0f };
	const float left [ 3 ] = { -1.0f, 0.0f, 0.0f };

	hit = play::bodies_ray ( game, false, side, left, 10.0f, 0xFFFFFFFFu, world::entity ( ), found );
	stock::bytes_copy ( &what, &found.what, 8 );
	report.expect ( hit && what == cube && stock::abs ( found.point.x - 0.5f ) < 0.001f && stock::abs ( found.normal.x - 1.0f ) < 0.001f && stock::abs ( found.distance - 4.5f ) < 0.001f, "a 3D ray meets the cube's near face, in the 3D world apart from the 2D one" );

}

void tests::bodies_children_move_in_their_parents_frame ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );
	bodies_size ( game, bodies_solid ( game, 10.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 10.0f, 1.0f, 10.0f );

	world::entity holder = world::world_create ( game );
	const double at [ 3 ] = { 10.0, 0.0, 0.0 };
	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 0.5f * stock::pi_float );

	stock::bytes_copy ( world::world_add ( game, holder, game.types.position ), at, 24 );
	stock::bytes_copy ( world::world_add ( game, holder, game.types.rotation ), &turned, 16 );

	world::entity crate = bodies_solid ( game, 0.0, 3.0, 1.0, TYPES_COLLIDER_BOX, true );

	world::hierarchy_set_parent ( game, crate, holder, 0 );
	bodies_run ( bench, 180 );

	stock::vector3d local = bodies_where ( game, crate );
	world::placed_transform placed = play::drawing_place ( game, crate );
	stock::writer line;

	line.add ( "a body under a moved and turned parent keeps its place in the parent's frame while it falls, at " ).real ( local.x ).letter ( ' ' ).real ( local.y ).letter ( ' ' ).real ( local.z );
	report.expect ( stock::abs ( local.x ) < 0.01 && stock::abs ( local.y - 0.5 ) < 0.02 && stock::abs ( local.z - 1.0 ) < 0.01, line.get ( ) );
	report.expect ( stock::abs ( placed.position.x - 11.0 ) < 0.01 && stock::abs ( placed.position.z ) < 0.01, "and lands where its parent puts it in the world" );

}

void tests::bodies_outlines_follow_the_collider ( check& report ) {

	world::world game;
	stock::list < stock::vector3d > lines;

	world::world_start ( game );

	world::entity crate = bodies_solid ( game, 1.0, 2.0, 3.0, TYPES_COLLIDER_BOX, false );
	world::entity ball = bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_SPHERE, false );
	world::entity drum = bodies_solid ( game, 0.0, 0.0, 0.0, TYPES_COLLIDER_CYLINDER, false );
	world::entity tile = bodies_flat ( game, 0.0, 0.0, lathe::COLLIDER_2D_BOX, false );
	world::entity bare = world::world_create ( game );

	bodies_size ( game, crate, 2.0f, 1.0f, 1.0f );

	bool inside = play::bodies_collider_lines ( game, crate, lines ) && lines.count ( ) == 24;

	for ( const stock::vector3d& p : lines )
		inside = inside && stock::abs ( stock::abs ( p.x - 1.0 ) - 1.0 ) < 1.0e-5 && stock::abs ( stock::abs ( p.y - 2.0 ) - 0.5 ) < 1.0e-5 && stock::abs ( stock::abs ( p.z - 3.0 ) - 0.5 ) < 1.0e-5;

	report.expect ( inside, "a box collider is outlined by its twelve edges at its corners, scaled with its entity" );
	report.expect ( play::bodies_collider_lines ( game, ball, lines ) && lines.count ( ) == 3 * BODIES_RING_STEPS * 2, "a ball by three rings" );
	report.expect ( play::bodies_collider_lines ( game, drum, lines ) && lines.count ( ) == 3 * BODIES_ROUND_SIDES * 2, "a cylinder by the edges of its sixteen sides" );
	report.expect ( play::bodies_collider_lines ( game, tile, lines ) && lines.count ( ) == 8, "a 2D box by four edges in its plane" );
	report.expect ( !play::bodies_collider_lines ( game, bare, lines ), "and an entity with no collider has no outline" );

	stock::list < graphics::mesh_line > drawn;
	const double eye [ 3 ] = { 0.0, 0.0, 10.0 };

	workshop::views_space_collider ( game, crate, eye, drawn );
	report.expect ( drawn.count ( ) == 12 && drawn [ 0 ].color [ 1 ] > drawn [ 0 ].color [ 0 ], "the scene view draws a selected box collider as twelve green lines" );

}

void tests::bodies_editor_fits_a_collider_to_the_solid ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	const char* kinds [ 6 ] = { "cube", "sphere", "plane", "capsule", "torus", "card" };
	const uint32_t wanted [ 6 ] = { TYPES_COLLIDER_BOX, TYPES_COLLIDER_SPHERE, TYPES_COLLIDER_BOX, TYPES_COLLIDER_CAPSULE, TYPES_COLLIDER_CYLINDER, TYPES_COLLIDER_BOX };
	const uint32_t moving [ 6 ] = { TYPES_BODY_DYNAMIC, TYPES_BODY_DYNAMIC, TYPES_BODY_STATIC, TYPES_BODY_DYNAMIC, TYPES_BODY_DYNAMIC, TYPES_BODY_DYNAMIC };

	for ( int32_t k = 0; k < 6; k++ ) {

		workshop::action_result solid = workshop::actions_command ( registry, at, stock::writer ( ).add ( "entity_create_3d kind=" ).add ( kinds [ k ] ).get ( ) );
		int32_t steps = bench.doc.at;
		workshop::action_result body = workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( solid.value ).get ( ) );
		world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( solid.value.get ( ) ) );
		uint32_t shape = 9;
		uint32_t kind = 9;
		float thin [ 5 ] = { };

		if ( !report.expect ( body.fine && one.valid ( ) && world::world_has ( bench.game, one, bench.game.types.rigid_body_3d ) && world::world_has ( bench.game, one, bench.game.types.collider_3d ), body.message.empty ( ) ? "body_add gives a solid a rigid body and a collider" : body.message.get ( ) ) )
			continue;

		stock::bytes_copy ( &kind, world::world_read ( bench.game, one, bench.game.types.rigid_body_3d ), 4 );
		stock::bytes_copy ( &shape, world::world_read ( bench.game, one, bench.game.types.collider_3d ), 4 );
		stock::bytes_copy ( thin, world::world_read ( bench.game, one, bench.game.types.collider_3d ) + 4, 20 );
		report.expect ( shape == wanted [ k ] && kind == moving [ k ] && bench.doc.at == steps + 1, "fitted to the solid's shape, as one step" );

		if ( k == 2 )
			report.expect ( thin [ 1 ] < 0.05f, "a plane gets a thin static box" );

		if ( k == 3 )
			report.expect ( thin [ 3 ] == 0.25f && thin [ 4 ] == 1.0f, "a capsule's collider is half as wide as it is tall, like the solid" );

		if ( k == 4 )
			report.expect ( thin [ 3 ] == 0.5f && thin [ 4 ] == 0.25f, "a torus's is as wide and as thick as the ring" );

		if ( k == 5 )
			report.expect ( thin [ 1 ] == 1.0f && thin [ 2 ] < 0.05f, "a card gets a thin upright box" );

	}

	workshop::action_result cube = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );
	workshop::action_result lift = workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add kind=kinematic id=" ).add ( cube.value ).get ( ) );
	world::entity carried = world::scenes_find ( bench.game, workshop::actions_id ( cube.value.get ( ) ) );
	uint32_t kind = 9;

	if ( lift.fine && carried.valid ( ) )
		stock::bytes_copy ( &kind, world::world_read ( bench.game, carried, bench.game.types.rigid_body_3d ), 4 );

	report.expect ( lift.fine && kind == TYPES_BODY_KINEMATIC, "and can make a kinematic body" );
	report.expect ( !workshop::actions_command ( registry, at, "body_add id=@99999" ).fine, "an entity that is not there is refused" );

}

void tests::bodies_editor_gives_flat_shapes_2d_bodies ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	const world::type_registry& types = bench.game.types;
	workshop::action_result round = workshop::actions_command ( registry, at, "entity_create_2d kind=circle" );
	workshop::action_result body = workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add kind=static id=" ).add ( round.value ).get ( ) );
	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( round.value.get ( ) ) );

	if ( !report.expect ( body.fine && one.valid ( ) && world::world_has ( bench.game, one, types.rigid_body_2d ) && world::world_has ( bench.game, one, types.collider_2d ), "body_add gives a flat circle a 2D body and a 2D collider" ) )
		return;

	uint32_t kind = 9;
	uint32_t shape = 9;

	stock::bytes_copy ( &kind, world::world_read ( bench.game, one, types.rigid_body_2d ), 4 );
	stock::bytes_copy ( &shape, world::world_read ( bench.game, one, types.collider_2d ), 4 );
	report.expect ( kind == lathe::BODY_STATIC, "of the kind asked for" );
	report.expect ( shape == lathe::COLLIDER_2D_CIRCLE, "and round like the shape" );
	report.expect ( !world::world_has ( bench.game, one, types.rigid_body_3d ) && !world::world_has ( bench.game, one, types.collider_3d ), "and nothing of 3D" );
	report.expect ( body.message == "gave it a static 2D body with a circle collider", body.message.get ( ) );

}

void tests::bodies_inspector_names_kinds_and_shapes ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t crate = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, crate, "rigid_body_3d.kind", "1" );
	workshop::journal_set ( bench.doc, crate, "collider_3d.shape", "2" );
	shell_bench_open ( bench );
	made.selected = crate;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Kinematic" ) != nullptr, "the inspector shows a body's kind by name, as a choice" );
	report.expect ( shell_node ( made, gui::node_kind::CHOICE, "Capsule" ) != nullptr, "and a collider's shape" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Gravity Scale" ) != nullptr && shell_node ( made, gui::node_kind::TEXT, "Angular Velocity" ) != nullptr && shell_node ( made, gui::node_kind::TEXT, "Bounce" ) != nullptr, "and names the fields in words" );

}

void tests::bodies_any_number_of_workers_gives_the_same_bits ( check& report ) {

	const int32_t sizes [ 3 ] = { 1, 3, 8 };
	bool same = true;

	for ( int32_t size : sizes ) {

		bodies_bench bench;
		jobs::pool workers;

		bodies_scene ( bench );
		workers.start ( size );
		bench.plan.workers = &workers;
		bodies_run ( bench, 240 );
		workers.stop ( );
		same = same && bodies_hash ( bench.game ) == BODIES_SCENE_HASH;

	}

	report.expect ( same, "one, three and eight workers end the scene in the bits it has with none" );

}

void tests::bodies_steady_ticks_take_no_memory ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;

	bodies_bench_start ( bench );
	bodies_size ( game, bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 100.0f, 1.0f, 100.0f );

	for ( int32_t i = 0; i < 200; i++ ) {

		world::entity one = bodies_solid ( game, ( i % 20 ) * 1.5, 0.5, ( i / 20 ) * 1.5, TYPES_COLLIDER_BOX, true );

		world::world_write ( game, one, game.types.rigid_body_3d ) [ 48 ] = 0;

	}

	bodies_run ( bench, 120 );

	int64_t before = stock::memory_cache_taken ( );

	bodies_run ( bench, 60 );
	report.same ( static_cast < int32_t > ( stock::memory_cache_taken ( ) - before ), 0, "sixty ticks of a world with 200 boxes at rest, kept awake, ask for no memory" );

}

void tests::bodies_thousand_entities_step_within_budget ( check& report ) {

	bodies_bench bench;
	world::world& game = bench.game;
	stock::list < int64_t > times;

	bodies_bench_start ( bench );
	bodies_size ( game, bodies_solid ( game, 0.0, -0.5, 0.0, TYPES_COLLIDER_BOX, false ), 100.0f, 1.0f, 100.0f );

	for ( int32_t i = 0; i < 1000; i++ )
		bodies_solid ( game, ( i % 10 ) * 1.5 - 6.75, 0.6 + ( ( i / 10 ) % 10 ) * 1.5, ( i / 100 ) * 1.5 - 6.75, TYPES_COLLIDER_BOX, true );

	for ( int32_t tick = 0; tick < 120; tick++ ) {

		int64_t began = os::clock_now ( );

		bodies_run ( bench, 1 );
		times.push ( os::clock_now ( ) - began );

	}

	stock::sort_stable ( times, [ ] ( int64_t a, int64_t b ) {

		return a < b;

	} );

#if defined ( LATHE_CHECKS )
	double budget = 60.0;
#else
	double budget = 15.0;
#endif

	double middle = static_cast < double > ( times [ times.count ( ) / 2 ] ) / 1.0e6;
	stock::writer line;
	stock::writer note;

	line.add ( "1000 boxes as entities, read from and written back to the world each tick, step in under " ).fixed ( budget, 0 ).add ( " ms a tick, the median tick took " ).fixed ( middle, 2 ).add ( " ms" );
	note.add ( "  " ).add ( line.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( middle < budget, line.get ( ) );

}

void tests::bodies_tests ( suite& into ) {

	into.add ( "bodies_types_name_every_byte", bodies_types_name_every_byte );
	into.add ( "bodies_types_match_the_sdk", bodies_types_match_the_sdk );
	into.add ( "bodies_fall_and_rest_on_colliders", bodies_fall_and_rest_on_colliders );
	into.add ( "bodies_of_two_surface_kinds_slide_and_bounce_apart", bodies_of_two_surface_kinds_slide_and_bounce_apart );
	into.add ( "bodies_collisions_reach_game_code_as_events", bodies_collisions_reach_game_code_as_events );
	into.add ( "bodies_follow_their_components", bodies_follow_their_components );
	into.add ( "bodies_rewind_replays_the_same_bits", bodies_rewind_replays_the_same_bits );
	into.add ( "bodies_scene_ends_in_fixed_bits", bodies_scene_ends_in_fixed_bits );
	into.add ( "bodies_planar_bodies_fall_in_their_plane", bodies_planar_bodies_fall_in_their_plane );
	into.add ( "bodies_rays_find_the_nearest_collider", bodies_rays_find_the_nearest_collider );
	into.add ( "bodies_children_move_in_their_parents_frame", bodies_children_move_in_their_parents_frame );
	into.add ( "bodies_outlines_follow_the_collider", bodies_outlines_follow_the_collider );
	into.add ( "bodies_editor_fits_a_collider_to_the_solid", bodies_editor_fits_a_collider_to_the_solid );
	into.add ( "bodies_editor_gives_flat_shapes_2d_bodies", bodies_editor_gives_flat_shapes_2d_bodies );
	into.add ( "bodies_inspector_names_kinds_and_shapes", bodies_inspector_names_kinds_and_shapes );
	into.add ( "bodies_any_number_of_workers_gives_the_same_bits", bodies_any_number_of_workers_gives_the_same_bits );
	into.add ( "bodies_steady_ticks_take_no_memory", bodies_steady_ticks_take_no_memory );
	into.add ( "bodies_thousand_entities_step_within_budget", bodies_thousand_entities_step_within_budget );

}