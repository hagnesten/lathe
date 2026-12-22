#include "tests/zones_tests/zones_tests.h"
#include "tests/physics_tests/physics_tests.h"
#include "physics/geometry/sinking/sinking.h"
#include "tests/journal_tests/journal_tests.h"
#include "play/bodies/bodies.h"
#include "play/zone_lines/zone_lines.h"
#include "workshop/actions/actions.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::zones_make ( world::world& game, const lathe::force_zone_3d& what, double x, double y, double z, float width, float height, float depth ) {

	world::entity one = bodies_solid ( game, x, y, z, TYPES_COLLIDER_BOX, false );
	const float size [ 3 ] = { width, height, depth };
	uint8_t* cell = world::world_write ( game, one, game.types.collider_3d );

	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::collider_3d, size ), size, 12 );
	cell [ __builtin_offsetof ( lathe::collider_3d, sensor ) ] = 1;
	stock::bytes_copy ( world::world_add ( game, one, game.types.force_zone_3d ), &what, sizeof ( what ) );

	return one;

}

world::entity tests::zones_make_flat ( world::world& game, const lathe::force_zone_2d& what, double x, double y, float width, float height ) {

	world::entity one = bodies_flat ( game, x, y, TYPES_COLLIDER_BOX, false );
	const float size [ 2 ] = { width, height };
	uint8_t* cell = world::world_write ( game, one, game.types.collider_2d );

	stock::bytes_copy ( cell + __builtin_offsetof ( lathe::collider_2d, size ), size, 8 );
	cell [ __builtin_offsetof ( lathe::collider_2d, sensor ) ] = 1;
	stock::bytes_copy ( world::world_add ( game, one, game.types.force_zone_2d ), &what, sizeof ( what ) );

	return one;

}

void tests::zones_mass ( world::world& game, world::entity one, float mass ) {

	bool flat = world::world_has ( game, one, game.types.rigid_body_2d );

	stock::bytes_copy ( world::world_write ( game, one, flat ? game.types.rigid_body_2d : game.types.rigid_body_3d ) + 4, &mass, 4 );

}

bool tests::zones_asleep ( const world::world& game, world::entity one ) {

	return world::world_read ( game, one, game.types.rigid_body_3d ) [ __builtin_offsetof ( lathe::rigid_body_3d, asleep ) ] != 0;

}

void tests::zones_measure_what_is_under_water ( check& report ) {

	physics::water_line line;
	physics::shape cube = physics_box ( 1.0f, 1.0f, 1.0f );
	physics::shape ball = physics_sphere ( 1.0f );
	physics::shape pill = physics_capsule ( 0.5f, 1.0f );

	line.height = 0.5f;

	physics::sunk part = physics::sinking_shape ( cube, nullptr, physics_at ( 3.0f, 0.0f, 0.0f ), line );

	report.close ( part.volume, 6.0, 0.0001, "a two meter cube three quarters under displaces six cubic meters" );
	report.close ( part.center.y, -0.25, 0.0001, "about the middle of what is under" );
	report.close ( part.center.x, 3.0, 0.0001, "straight below it" );

	line.height = 0.0f;
	part = physics::sinking_shape ( cube, nullptr, physics_turned ( 0.0f, 0.0f, 0.0f, { 0.0f, 0.0f, 1.0f }, stock::pi_float / 4.0f ), line );
	report.close ( part.volume, 4.0, 0.0001, "standing on an edge and half under it displaces half" );
	report.close ( part.center.y, -stock::sqrt ( 2.0 ) / 3.0, 0.0001, "about the middle of the lower prism, a third of its height down" );

	line.height = -0.5f;
	part = physics::sinking_shape ( ball, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line );
	report.close ( part.volume, stock::pi * 0.25 * 2.5 / 3.0, 0.0001, "a cap half a meter high" );
	report.close ( part.center.y, -0.675, 0.0001, "whose middle is 3 * 1.5 * 1.5 / 10 below the ball's" );

	line.height = 1.0f;
	part = physics::sinking_shape ( pill, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line );

	double tube = stock::pi * 0.25 * 2.0;
	double cap = stock::pi * 0.125 * 2.0 / 3.0;

	report.close ( part.volume, tube + cap, 0.01, "an upright capsule under to its shoulders" );
	report.close ( part.center.y, cap * -1.1875 / ( tube + cap ), 0.005, "is weighed down by its lower cap" );

	line.height = 5.0f;
	report.close ( physics::sinking_shape ( pill, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line ).volume, tube + 2.0 * cap, 0.0001, "and all of it when it is all under" );
	line.height = -5.0f;
	report.expect ( physics::sinking_shape ( pill, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line ).volume == 0.0f, "none of it when it is above" );

}

void tests::zones_measure_areas_in_the_plane ( check& report ) {

	physics::water_line line;
	physics::shape box = physics_box ( 1.0f, 1.0f, 0.5f );
	physics::shape disc = physics_sphere ( 1.0f );
	physics::shape pill = physics_capsule ( 0.5f, 1.0f );

	box.flat = true;
	disc.flat = true;
	pill.flat = true;
	disc.half.z = 0.5f;
	pill.half.z = 0.5f;
	line.height = 0.5f;
	report.close ( physics::sinking_shape ( box, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line ).volume, 3.0, 0.0001, "a two unit square three quarters under covers three square units" );

	line.height = 0.0f;

	physics::sunk part = physics::sinking_shape ( disc, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line );

	report.close ( part.volume, stock::pi / 2.0, 0.0001, "half a disc" );
	report.close ( part.center.y, -4.0 / ( 3.0 * stock::pi ), 0.0001, "has its middle 4 / 3 pi of its radius down" );

	part = physics::sinking_shape ( pill, nullptr, physics_at ( 0.0f, 0.0f, 0.0f ), line );
	report.close ( part.volume, 1.0 + stock::pi * 0.125, 0.001, "half a stadium" );

}

void tests::zones_float_bodies_at_their_waterline ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d water;

	bodies_bench_start ( bench );
	water.kind = lathe::ZONE_WATER;
	water.drag = 3.0f;
	water.turn_drag = 3.0f;
	zones_make ( bench.game, water, 0.0, -5.0, 0.0, 40.0f, 10.0f, 40.0f );

	world::entity wood = bodies_solid ( bench.game, -4.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity heavy = bodies_solid ( bench.game, 0.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity stone = bodies_solid ( bench.game, 4.0, 1.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity ball = bodies_solid ( bench.game, 8.0, 1.0, 0.0, TYPES_COLLIDER_SPHERE, true );

	bodies_size ( bench.game, wood, 2.0f, 0.5f, 2.0f );
	bodies_size ( bench.game, heavy, 2.0f, 0.5f, 2.0f );
	zones_mass ( bench.game, wood, 500.0f );
	zones_mass ( bench.game, heavy, 1800.0f );
	zones_mass ( bench.game, stone, 2500.0f );
	zones_mass ( bench.game, ball, 1000.0f * stock::pi_float / 12.0f );
	bodies_run ( bench, 900 );
	report.close ( bodies_where ( bench.game, wood ).y, 0.125, 0.01, "a raft half a meter thick and a quarter as dense as water floats a quarter under" );
	report.close ( bodies_where ( bench.game, heavy ).y, -0.2, 0.01, "at nine tenths, a tenth shows" );
	report.close ( bodies_where ( bench.game, ball ).y, 0.0, 0.01, "a ball half as dense floats at its middle" );
	report.expect ( bodies_where ( bench.game, stone ).y < -9.0, "a stone sinks" );
	report.expect ( zones_asleep ( bench.game, wood ), "a floating raft still falls asleep" );
	report.expect ( zones_asleep ( bench.game, heavy ), "so does a low one" );
	report.expect ( zones_asleep ( bench.game, ball ), "and a ball" );

}

void tests::zones_push_by_mass_or_by_force ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d wind;

	bodies_bench_start ( bench );
	wind.push = { 0.0f, 19.81f, 0.0f };
	zones_make ( bench.game, wind, 0.0, 0.0, 0.0, 4.0f, 200.0f, 4.0f );
	wind.by_mass = false;
	wind.push = { 0.0f, 19.62f, 0.0f };
	zones_make ( bench.game, wind, 10.0, 0.0, 0.0, 4.0f, 200.0f, 4.0f );

	world::entity light = bodies_solid ( bench.game, -1.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity heavy = bodies_solid ( bench.game, 1.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity hung = bodies_solid ( bench.game, 10.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity outside = bodies_solid ( bench.game, 20.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );

	zones_mass ( bench.game, heavy, 50.0f );
	zones_mass ( bench.game, hung, 2.0f );
	bodies_run ( bench, 60 );
	report.close ( bodies_where ( bench.game, light ).y, 5.0, 0.1, "ten meters a second squared more than gravity lifts five meters in a second" );
	report.close ( bodies_where ( bench.game, heavy ).y, bodies_where ( bench.game, light ).y, 0.0001, "whatever the mass" );
	report.close ( bodies_where ( bench.game, hung ).y, 0.0, 0.001, "as a plain force it holds up exactly the weight it equals" );
	report.close ( bodies_where ( bench.game, outside ).y, -4.9, 0.1, "and outside the zone things fall" );

}

void tests::zones_draw_and_fade ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d star;
	const uint32_t fades [ 3 ] = { lathe::ZONE_FADE_NONE, lathe::ZONE_FADE_DISTANCE, lathe::ZONE_FADE_SQUARE };
	const double speeds [ 3 ] = { 12.0, 6.0, 3.0 };
	world::entity bodies [ 3 ];

	bodies_bench_start ( bench );
	star.kind = lathe::ZONE_DRAW;
	star.pull = 12.0f;
	star.near = 5.0f;

	for ( int32_t i = 0; i < 3; i++ ) {

		star.fade = fades [ i ];
		zones_make ( bench.game, star, 100.0 * i, 0.0, 0.0, 40.0f, 40.0f, 40.0f );
		bodies [ i ] = bodies_solid ( bench.game, 100.0 * i + 10.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );

	}

	bodies_run ( bench, 1 );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector3 velocity;

		stock::bytes_copy ( &velocity, world::world_read ( bench.game, bodies [ i ], bench.game.types.rigid_body_3d ) + __builtin_offsetof ( lathe::rigid_body_3d, velocity ), 12 );
		report.close ( velocity.x * -60.0, speeds [ i ], 0.02, "at twice the near distance the pull is whole, a half or a quarter" );

	}

}

void tests::zones_carry_bodies_with_their_flow ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d river;
	stock::vector3 velocity;

	bodies_bench_start ( bench );
	river.kind = lathe::ZONE_WATER;
	river.flow = { 2.0f, 0.0f, 0.0f };
	river.drag = 4.0f;
	river.turn_drag = 4.0f;
	stock::bytes_copy ( world::world_add ( bench.game, bodies_solid ( bench.game, 0.0, -400.0, 0.0, TYPES_COLLIDER_BOX, false ), bench.game.types.force_zone_3d ), &river, sizeof ( river ) );

	world::entity log = bodies_solid ( bench.game, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity source = world::world_create ( bench.game );

	zones_mass ( bench.game, log, 500.0f );
	bodies_run ( bench, 30 );
	report.expect ( bodies_where ( bench.game, log ).y < -1.0, "outside the small zone the log falls" );

	const double none [ 3 ] = { };

	stock::bytes_copy ( world::world_add ( bench.game, source, bench.game.types.position ), none, sizeof ( none ) );
	stock::bytes_copy ( world::world_add ( bench.game, source, bench.game.types.force_zone_3d ), &river, sizeof ( river ) );
	bodies_run ( bench, 900 );
	stock::bytes_copy ( &velocity, world::world_read ( bench.game, log, bench.game.types.rigid_body_3d ) + __builtin_offsetof ( lathe::rigid_body_3d, velocity ), 12 );
	report.close ( velocity.x, 2.0, 0.01, "a zone with no collider reaches everywhere, and its river carries the log at its own speed" );
	report.close ( bodies_where ( bench.game, log ).y, 0.0, 0.01, "half under the level of the zone's entity" );

}

void tests::zones_wake_what_sleeps_in_them ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d water;

	bodies_bench_start ( bench );
	water.kind = lathe::ZONE_WATER;
	water.drag = 4.0f;
	water.turn_drag = 4.0f;

	world::entity pool = zones_make ( bench.game, water, 0.0, -5.0, 0.0, 10.0f, 10.0f, 10.0f );
	world::entity ball = bodies_solid ( bench.game, 0.0, 0.0, 0.0, TYPES_COLLIDER_SPHERE, true );

	zones_mass ( bench.game, ball, 1000.0f * stock::pi_float / 12.0f );
	bodies_run ( bench, 300 );
	report.expect ( zones_asleep ( bench.game, ball ), "a floating ball falls asleep" );

	water.density = 2000.0f;
	stock::bytes_copy ( world::world_write ( bench.game, pool, bench.game.types.force_zone_3d ), &water, sizeof ( water ) );
	bodies_run ( bench, 300 );
	report.close ( bodies_where ( bench.game, ball ).y, 0.1736, 0.01, "denser water wakes it and lifts it" );

	const double lower [ 3 ] = { 0.0, -6.0, 0.0 };

	stock::bytes_copy ( world::world_write ( bench.game, pool, bench.game.types.position ), lower, sizeof ( lower ) );
	bodies_run ( bench, 300 );
	report.close ( bodies_where ( bench.game, ball ).y, -0.8264, 0.01, "it follows the water down" );
	report.expect ( zones_asleep ( bench.game, ball ), "and sleeps there" );
	world::world_destroy ( bench.game, pool );
	bodies_run ( bench, 30 );
	report.expect ( bodies_where ( bench.game, ball ).y < -1.9, "with the water gone it falls" );

}

void tests::zones_act_in_the_plane ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_2d water;
	lathe::force_zone_2d wind;

	bodies_bench_start ( bench );
	water.kind = lathe::ZONE_WATER;
	water.drag = 4.0f;
	water.turn_drag = 4.0f;
	wind.push = { 5.0f, 9.81f };
	zones_make_flat ( bench.game, water, 0.0, -5.0, 10.0f, 10.0f );
	zones_make_flat ( bench.game, wind, 50.0, 0.0, 40.0f, 10.0f );

	world::entity crate = bodies_flat ( bench.game, 0.0, 1.0, TYPES_COLLIDER_BOX, true );
	world::entity leaf = bodies_flat ( bench.game, 40.0, 0.0, TYPES_COLLIDER_BOX, true );
	double place [ 2 ] = { };

	bodies_run ( bench, 60 );
	stock::bytes_copy ( place, world::world_read ( bench.game, leaf, bench.game.types.position_2d ), sizeof ( place ) );
	report.close ( place [ 0 ], 42.5, 0.05, "a sideways wind moves it half of five units in a second" );
	report.close ( place [ 1 ], 0.0, 0.001, "and holds it up" );
	bodies_run ( bench, 600 );
	stock::bytes_copy ( place, world::world_read ( bench.game, crate, bench.game.types.position_2d ), sizeof ( place ) );
	report.close ( place [ 1 ], 0.0, 0.01, "a crate half as dense as the water floats half under" );

}

void tests::zones_give_the_same_bits_when_rebuilt ( check& report ) {

	bodies_bench bench;
	lathe::force_zone_3d water;
	lathe::force_zone_3d swirl;
	world::snapshot halfway;

	bodies_bench_start ( bench );
	water.kind = lathe::ZONE_WATER;
	water.drag = 1.0f;
	water.turn_drag = 1.0f;
	swirl.kind = lathe::ZONE_DRAW;
	swirl.fade = lathe::ZONE_FADE_DISTANCE;
	zones_make ( bench.game, water, 0.0, -5.0, 0.0, 20.0f, 10.0f, 20.0f );
	zones_make ( bench.game, swirl, 0.0, 1.0, 0.0, 12.0f, 12.0f, 12.0f );

	for ( int32_t i = 0; i < 24; i++ )
		zones_mass ( bench.game, bodies_solid ( bench.game, ( i % 6 ) * 1.3 - 3.2, 1.0 + ( i / 6 ) * 1.2, ( i % 4 ) * 1.1 - 1.6, static_cast < uint32_t > ( i % 5 ), true ), 200.0f + 60.0f * i );

	bodies_run ( bench, 120 );
	world::snapshot_take ( bench.game, halfway );
	bodies_run ( bench, 240 );

	uint64_t first = bodies_hash ( bench.game );

	world::snapshot_restore ( bench.game, halfway );
	bodies_run ( bench, 240 );
	report.expect ( bodies_hash ( bench.game ) == first, "played again from a snapshot, the water does the same to the bit" );
	report.expect ( first == ZONES_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::zones_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result pool = workshop::actions_command ( registry, at, "zone_add kind=water" );
	workshop::action_result fan = workshop::actions_command ( registry, at, "zone_add kind=push flat=true" );

	if ( !report.expect ( pool.fine && fan.fine, pool.message.get ( ) ) )
		return;

	world::entity water = world::scenes_find ( bench.game, workshop::actions_id ( pool.value.get ( ) ) );
	world::entity wind = world::scenes_find ( bench.game, workshop::actions_id ( fan.value.get ( ) ) );
	const uint8_t* cell = world::world_read ( bench.game, water, bench.game.types.force_zone_3d );

	report.expect ( cell && cell [ 0 ] == lathe::ZONE_WATER && world::world_read ( bench.game, water, bench.game.types.collider_3d ) [ __builtin_offsetof ( lathe::collider_3d, sensor ) ] == 1, "water is a sensor with a zone" );
	report.expect ( world::world_has ( bench.game, wind, bench.game.types.force_zone_2d ) && world::world_has ( bench.game, wind, bench.game.types.position_2d ), "a flat zone is made in the 2D world" );
	report.expect ( bench.doc.at == steps + 2, "each in one step" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "zone_add id=" ).add ( pool.value ).get ( ) ).fine, "an entity is one zone" );
	report.expect ( play::zone_lines ( bench.game, water, false, lines ) && lines.count ( ) == 20, "water draws its level as a grid of five lines each way" );
	report.close ( lines [ 0 ].y, 0.0, 0.0001, "at the top of its collider" );
	report.expect ( play::zone_lines ( bench.game, wind, true, lines ) && lines.count ( ) == 6, "a wind draws one arrow" );
	report.close ( lines [ 1 ].y - lines [ 0 ].y, 1.5, 0.0001, "along its push" );

	workshop::action_result crate = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );

	workshop::actions_command ( registry, at, stock::writer ( ).add ( "body_add id=" ).add ( crate.value ).get ( ) );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "zone_add id=" ).add ( crate.value ).get ( ) ).fine, "a body is not a zone" );

}

void tests::zones_tests ( suite& into ) {

	into.add ( "zones_measure_what_is_under_water", zones_measure_what_is_under_water );
	into.add ( "zones_measure_areas_in_the_plane", zones_measure_areas_in_the_plane );
	into.add ( "zones_float_bodies_at_their_waterline", zones_float_bodies_at_their_waterline );
	into.add ( "zones_push_by_mass_or_by_force", zones_push_by_mass_or_by_force );
	into.add ( "zones_draw_and_fade", zones_draw_and_fade );
	into.add ( "zones_carry_bodies_with_their_flow", zones_carry_bodies_with_their_flow );
	into.add ( "zones_wake_what_sleeps_in_them", zones_wake_what_sleeps_in_them );
	into.add ( "zones_act_in_the_plane", zones_act_in_the_plane );
	into.add ( "zones_give_the_same_bits_when_rebuilt", zones_give_the_same_bits_when_rebuilt );
	into.add ( "zones_are_made_by_an_action", zones_are_made_by_an_action );

}