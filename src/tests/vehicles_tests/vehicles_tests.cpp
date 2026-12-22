#include "tests/vehicles_tests/vehicles_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "play/bodies/bodies.h"
#include "play/drawing/drawing.h"
#include "play/vehicle_lines/vehicle_lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"
#include "world/snapshots/snapshots.h"
#include "workshop/actions/actions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::vehicles_ground ( world::world& game, double top ) {

	world::entity one = bodies_solid ( game, 0.0, top - 0.5, 0.0, TYPES_COLLIDER_BOX, false );
	const float size [ 3 ] = { 1000.0f, 1.0f, 1000.0f };

	stock::bytes_copy ( world::world_write ( game, one, game.types.collider_3d ) + __builtin_offsetof ( lathe::collider_3d, size ), size, sizeof ( size ) );

	return one;

}

world::entity tests::vehicles_make ( world::world& game, const lathe::vehicle& what, double x, double y, double z, world::entity* wheels ) {

	world::entity one = bodies_solid ( game, x, y, z, TYPES_COLLIDER_BOX, true );
	const float size [ 3 ] = { 1.8f, 0.5f, 4.0f };

	stock::bytes_copy ( world::world_write ( game, one, game.types.collider_3d ) + __builtin_offsetof ( lathe::collider_3d, size ), size, sizeof ( size ) );
	zones_mass ( game, one, 1200.0f );
	stock::bytes_copy ( world::world_add ( game, one, game.types.vehicle ), &what, sizeof ( what ) );

	for ( int32_t i = 0; i < 4; i++ ) {

		lathe::vehicle_wheel wheel;
		const double place [ 3 ] = { i % 2 == 0 ? -0.8 : 0.8, -0.25, i < 2 ? -1.3 : 1.3 };

		wheels [ i ] = world::world_create ( game );
		wheel.turn = i < 2 ? 35.0f : 0.0f;
		wheel.driven = i >= 2;
		stock::bytes_copy ( world::world_add ( game, wheels [ i ], game.types.position ), place, sizeof ( place ) );
		stock::bytes_copy ( world::world_add ( game, wheels [ i ], game.types.vehicle_wheel ), &wheel, sizeof ( wheel ) );
		world::hierarchy_set_parent ( game, wheels [ i ], one, i );

	}

	return one;

}

void tests::vehicles_set ( world::world& game, world::entity one, const lathe::vehicle& what ) {

	stock::bytes_copy ( world::world_write ( game, one, game.types.vehicle ), &what, sizeof ( what ) );

}

lathe::vehicle tests::vehicles_state ( const world::world& game, world::entity one ) {

	lathe::vehicle made;

	stock::bytes_copy ( &made, world::world_read ( game, one, game.types.vehicle ), sizeof ( made ) );

	return made;

}

lathe::vehicle_wheel tests::vehicles_wheel ( const world::world& game, world::entity one ) {

	lathe::vehicle_wheel made;

	stock::bytes_copy ( &made, world::world_read ( game, one, game.types.vehicle_wheel ), sizeof ( made ) );

	return made;

}

void tests::vehicles_drive_and_turn_their_wheels ( check& report ) {

	bodies_bench bench;
	lathe::vehicle what;
	world::entity wheels [ 4 ];

	bodies_bench_start ( bench );

	world::entity ground = vehicles_ground ( bench.game, 0.0 );
	world::entity car = vehicles_make ( bench.game, what, 0.0, 0.6, 0.0, wheels );

	bodies_run ( bench, 60 );
	report.close ( bodies_where ( bench.game, car ).y, 0.6, 0.002, "a parked car stays at its height" );
	lathe::entity under = vehicles_wheel ( bench.game, wheels [ 0 ] ).ground;

	report.expect ( stock::bytes_equal ( &under, &ground, sizeof ( ground ) ), "and its wheels name what they stand on" );
	what = vehicles_state ( bench.game, car );
	what.throttle = 0.5f;
	what.steer = 1.0f;
	vehicles_set ( bench.game, car, what );
	bodies_run ( bench, 120 );

	lathe::vehicle now = vehicles_state ( bench.game, car );
	lathe::vehicle_wheel left = vehicles_wheel ( bench.game, wheels [ 0 ] );
	lathe::vehicle_wheel right = vehicles_wheel ( bench.game, wheels [ 1 ] );
	stock::quaternion held;

	stock::bytes_copy ( &held, world::world_read ( bench.game, wheels [ 1 ], bench.game.types.rotation ), sizeof ( held ) );

	stock::vector3 axle = stock::rotate ( held, { 1.0f, 0.0f, 0.0f } );

	report.expect ( now.speed > 2.0f && bodies_where ( bench.game, car ).z < -1.0 && bodies_where ( bench.game, car ).x > 0.1, stock::writer ( ).add ( "it drives off along -z and turns right, " ).fixed ( now.speed, 2 ).add ( " m/s" ).get ( ) );
	report.expect ( left.spin > 2.0f && right.turned > left.turned && left.turned > 10.0f, "its wheels turn, the inner one of the curve further" );
	report.close ( axle.z, stock::sin ( right.turned * stock::pi_float / 180.0f ), 0.001, "and the wheel's entity turns with it" );
	report.expect ( now.engine_speed > 900.0f && now.gear >= 1, "in gear, with its engine above idle" );

}

void tests::vehicles_sleep_and_wake_with_their_ground ( check& report ) {

	bodies_bench bench;
	lathe::vehicle what;
	world::entity wheels [ 4 ];

	bodies_bench_start ( bench );

	world::entity ground = vehicles_ground ( bench.game, 0.0 );
	world::entity car = vehicles_make ( bench.game, what, 0.0, 0.6, 0.0, wheels );

	bodies_run ( bench, 240 );
	report.expect ( zones_asleep ( bench.game, car ), "a parked car falls asleep" );

	const double lower [ 3 ] = { 0.0, -1.5, 0.0 };

	stock::bytes_copy ( world::world_write ( bench.game, ground, bench.game.types.position ), lower, sizeof ( lower ) );
	bodies_run ( bench, 240 );
	report.close ( bodies_where ( bench.game, car ).y, -0.4, 0.003, "with its ground a meter lower it wakes and settles there" );
	report.expect ( zones_asleep ( bench.game, car ), "asleep again" );
	what = vehicles_state ( bench.game, car );
	what.throttle = 1.0f;
	vehicles_set ( bench.game, car, what );
	bodies_run ( bench, 60 );
	report.expect ( vehicles_state ( bench.game, car ).speed > 1.0f, "its pedal wakes it" );
	world::world_destroy ( bench.game, ground );
	bodies_run ( bench, 60 );
	report.expect ( bodies_where ( bench.game, car ).y < -4.0 && !vehicles_wheel ( bench.game, wheels [ 0 ] ).touching, "with no ground it falls" );

}

void tests::vehicles_lose_and_gain_wheels ( check& report ) {

	bodies_bench bench;
	lathe::vehicle what;
	world::entity wheels [ 4 ];
	stock::quaternion turned;

	bodies_bench_start ( bench );
	vehicles_ground ( bench.game, 0.0 );

	world::entity car = vehicles_make ( bench.game, what, 0.0, 0.6, 0.0, wheels );

	auto low = [ & ] ( ) {

		stock::bytes_copy ( &turned, world::world_read ( bench.game, car, bench.game.types.rotation ), sizeof ( turned ) );

		return bodies_where ( bench.game, car ).y + static_cast < double > ( stock::rotate ( turned, { 0.8f, -0.25f, -1.3f } ).y );

	};

	bodies_run ( bench, 60 );
	report.close ( low ( ), 0.35, 0.003, "on four wheels every corner is a wheel's radius above the ground" );
	world::world_destroy ( bench.game, wheels [ 1 ] );
	bodies_run ( bench, 240 );
	report.expect ( low ( ) < 0.1, "without its front right wheel it lies on that corner" );

	lathe::vehicle_wheel fresh;
	const double corner [ 3 ] = { 0.8, -0.25, -1.3 };

	wheels [ 1 ] = world::world_create ( bench.game );
	stock::bytes_copy ( world::world_add ( bench.game, wheels [ 1 ], bench.game.types.position ), corner, sizeof ( corner ) );
	stock::bytes_copy ( world::world_add ( bench.game, wheels [ 1 ], bench.game.types.vehicle_wheel ), &fresh, sizeof ( fresh ) );
	world::hierarchy_set_parent ( bench.game, wheels [ 1 ], car, 1 );
	bodies_run ( bench, 240 );
	report.close ( low ( ), 0.35, 0.01, "a new one lifts it up again" );

}

void tests::vehicles_give_the_same_bits_when_rebuilt ( check& report ) {

	bodies_bench bench;
	world::snapshot halfway;
	world::entity wheels [ 4 ];

	bodies_bench_start ( bench );
	vehicles_ground ( bench.game, 0.0 );

	for ( int32_t i = 0; i < 6; i++ ) {

		lathe::vehicle what;

		what.kind = static_cast < uint32_t > ( i % 3 );
		what.split = static_cast < uint32_t > ( i / 2 );
		what.throttle = 0.4f + 0.1f * static_cast < float > ( i );
		what.steer = 0.3f * static_cast < float > ( i % 4 ) - 0.4f;
		vehicles_make ( bench.game, what, i * 5.0 - 12.0, 0.6, 0.0, wheels );

	}

	for ( int32_t i = 0; i < 12; i++ )
		bodies_solid ( bench.game, i * 2.2 - 12.0, 0.5, -8.0 - i % 3, static_cast < uint32_t > ( i % 3 ), true );

	bodies_run ( bench, 60 );
	world::snapshot_take ( bench.game, halfway );
	bodies_run ( bench, 180 );

	uint64_t first = bodies_hash ( bench.game );

	world::snapshot_restore ( bench.game, halfway );
	bodies_run ( bench, 180 );
	report.expect ( bodies_hash ( bench.game ) == first, "driven again from a snapshot, every vehicle does the same to the bit" );
	report.expect ( first == VEHICLES_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::vehicles_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;
	const world::entity* below = nullptr;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result car = workshop::actions_command ( registry, at, "vehicle_add" );
	workshop::action_result tank = workshop::actions_command ( registry, at, "vehicle_add kind=tracks" );

	if ( !report.expect ( car.fine && tank.fine, car.message.get ( ) ) )
		return;

	world::entity made = world::scenes_find ( bench.game, workshop::actions_id ( car.value.get ( ) ) );
	world::entity heavy = world::scenes_find ( bench.game, workshop::actions_id ( tank.value.get ( ) ) );

	report.expect ( bench.doc.at == steps + 2, "each in one step" );
	report.same ( world::hierarchy_children ( bench.game, made, below ), 5, "a car is a body and four wheels" );
	report.same ( world::hierarchy_children ( bench.game, heavy, below ), 11, "a tank a body and ten" );
	report.expect ( play::vehicle_lines ( bench.game, made, lines ) && lines.count ( ) == 4 * ( 4 * BODIES_RING_STEPS + 4 ), "its wheels are drawn as two rings, an axle and the way of the spring" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "vehicle_add id=" ).add ( car.value ).get ( ) ).fine, "an entity is one vehicle" );

	workshop::action_result crate = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );

	workshop::actions_command ( registry, at, stock::writer ( ).add ( "field_set field=scale.value values=\"2 1 4\" id=" ).add ( crate.value ).get ( ) );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "vehicle_add id=" ).add ( crate.value ).get ( ) );

	world::entity box = world::scenes_find ( bench.game, workshop::actions_id ( crate.value.get ( ) ) );

	if ( !report.same ( world::hierarchy_children ( bench.game, box, below ), 4, "a stretched cube gets its wheels too" ) )
		return;

	report.close ( play::drawing_place ( bench.game, below [ 0 ] ).position.x, -0.88, 0.001, "at its left side, whatever its scale" );

}

void tests::vehicles_tests ( suite& into ) {

	into.add ( "vehicles_drive_and_turn_their_wheels", vehicles_drive_and_turn_their_wheels );
	into.add ( "vehicles_sleep_and_wake_with_their_ground", vehicles_sleep_and_wake_with_their_ground );
	into.add ( "vehicles_lose_and_gain_wheels", vehicles_lose_and_gain_wheels );
	into.add ( "vehicles_give_the_same_bits_when_rebuilt", vehicles_give_the_same_bits_when_rebuilt );
	into.add ( "vehicles_are_made_by_an_action", vehicles_are_made_by_an_action );

}