#include "tests/surfaces_tests/surfaces_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/moving_tests/moving_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "play/surface_lines/surface_lines.h"
#include "play/tiling/tiling.h"
#include "workshop/actions/actions.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/snapshots/snapshots.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::surfaces_slab ( world::world& game, double x, double y, double z, float width, float height, float depth ) {

	world::entity one = bodies_solid ( game, x, y, z, TYPES_COLLIDER_BOX, false );
	const float size [ 3 ] = { width, height, depth };

	stock::bytes_copy ( world::world_write ( game, one, game.types.collider_3d ) + __builtin_offsetof ( lathe::collider_3d, size ), size, 12 );

	return one;

}

world::entity tests::surfaces_slab_flat ( world::world& game, double x, double y, float width, float height ) {

	world::entity one = bodies_flat ( game, x, y, TYPES_COLLIDER_BOX, false );
	const float size [ 2 ] = { width, height };

	stock::bytes_copy ( world::world_write ( game, one, game.types.collider_2d ) + __builtin_offsetof ( lathe::collider_2d, size ), size, 8 );

	return one;

}

void tests::surfaces_give ( world::world& game, world::entity one, int32_t type, const void* what, int32_t size ) {

	uint8_t* cell = world::world_has ( game, one, type ) ? world::world_write ( game, one, type ) : world::world_add ( game, one, type );

	stock::bytes_copy ( cell, what, size );

}

void tests::surfaces_throw ( world::world& game, world::entity one, stock::vector3 velocity ) {

	bool flat = world::world_has ( game, one, game.types.rigid_body_2d );
	uint8_t* cell = world::world_write ( game, one, flat ? game.types.rigid_body_2d : game.types.rigid_body_3d );

	stock::bytes_copy ( cell + ( flat ? __builtin_offsetof ( lathe::rigid_body_2d, velocity ) : __builtin_offsetof ( lathe::rigid_body_3d, velocity ) ), &velocity, flat ? 8 : 12 );

}

stock::vector3 tests::surfaces_speed ( const world::world& game, world::entity one ) {

	stock::vector3 velocity;

	stock::bytes_copy ( &velocity, world::world_read ( game, one, game.types.rigid_body_3d ) + __builtin_offsetof ( lathe::rigid_body_3d, velocity ), 12 );

	return velocity;

}

void tests::surfaces_carry_what_lies_on_them ( check& report ) {

	bodies_bench bench;
	lathe::conveyor_3d belt;

	bodies_bench_start ( bench );
	belt.speed = { 2.0f, 0.0f, 0.0f };

	world::entity slab = surfaces_slab ( bench.game, 10.0, -0.5, 0.0, 40.0f, 1.0f, 4.0f );
	world::entity crate = bodies_solid ( bench.game, 0.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity left = bodies_solid ( bench.game, 0.0, 0.5, 10.0, TYPES_COLLIDER_BOX, true );

	surfaces_slab ( bench.game, 10.0, -0.5, 10.0, 40.0f, 1.0f, 4.0f );
	surfaces_give ( bench.game, slab, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );
	bodies_run ( bench, 180 );
	report.close ( surfaces_speed ( bench.game, crate ).x, 2.0, 0.001, "a crate runs with the belt" );
	report.close ( bodies_where ( bench.game, crate ).x, 6.0 - 4.0 / ( 2.0 * 0.6 * 9.81 ), 0.02, "having slipped only while friction brought it to speed" );
	report.close ( bodies_where ( bench.game, crate ).z, 0.0, 0.001, "straight along it" );
	report.close ( bodies_where ( bench.game, slab ).x, 10.0, 0.0, "the slab itself stays" );
	report.close ( bodies_where ( bench.game, left ).x, 0.0, 0.001, "and other ground carries nothing" );

}

void tests::surfaces_wake_and_stop_what_they_carry ( check& report ) {

	bodies_bench bench;
	lathe::conveyor_3d belt;

	bodies_bench_start ( bench );
	belt.speed = { 0.0f, 0.0f, 0.0f };

	world::entity slab = surfaces_slab ( bench.game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 4.0f );
	world::entity crate = bodies_solid ( bench.game, 0.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity upper = bodies_solid ( bench.game, 0.0, 1.5, 0.0, TYPES_COLLIDER_BOX, true );

	surfaces_give ( bench.game, slab, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );
	bodies_run ( bench, 120 );
	report.expect ( zones_asleep ( bench.game, crate ) && zones_asleep ( bench.game, upper ), "a stack sleeps on a belt that stands still" );
	belt.speed = { 1.0f, 0.0f, 0.0f };
	surfaces_give ( bench.game, slab, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );
	bodies_run ( bench, 120 );
	report.close ( surfaces_speed ( bench.game, crate ).x, 1.0, 0.001, "starting the belt wakes and carries it" );
	report.close ( surfaces_speed ( bench.game, upper ).x, 1.0, 0.001, "with what stands on it" );
	report.expect ( !zones_asleep ( bench.game, crate ), "and nothing falls asleep on the way" );
	belt.speed = { 0.0f, 0.0f, 0.0f };
	surfaces_give ( bench.game, slab, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );
	bodies_run ( bench, 120 );
	report.expect ( zones_asleep ( bench.game, crate ) && zones_asleep ( bench.game, upper ), "once it stops they sleep again" );

}

void tests::surfaces_turn_what_lies_on_them ( check& report ) {

	bodies_bench bench;
	lathe::conveyor_3d plate;

	bodies_bench_start ( bench );
	plate.speed = { 0.0f, 0.0f, 0.0f };
	plate.turn = 90.0f;

	world::entity disc = surfaces_slab ( bench.game, 5.0, -0.5, 3.0, 8.0f, 1.0f, 8.0f );
	world::entity cup = bodies_solid ( bench.game, 6.0, 0.5, 3.0, TYPES_COLLIDER_BOX, true );

	surfaces_give ( bench.game, disc, bench.game.types.conveyor_3d, &plate, sizeof ( plate ) );
	bodies_run ( bench, 120 );

	stock::vector3d before = bodies_where ( bench.game, cup ) - stock::vector3d { 5.0, 0.5, 3.0 };

	bodies_run ( bench, 60 );

	stock::vector3d after = bodies_where ( bench.game, cup ) - stock::vector3d { 5.0, 0.5, 3.0 };
	double size = stock::length ( before );

	report.expect ( size > 0.99 && size < 1.3, "a turntable keeps what friction can hold near its place" );
	report.close ( stock::length ( after ), size, size * 0.02, "going round at one distance" );
	report.close ( stock::dot ( before, after ) / ( size * size ), 0.0, 0.01, "a quarter turn in a second at ninety degrees a second" );
	report.expect ( before.z * after.x - before.x * after.z > 0.0, "counterclockwise seen from above" );

}

void tests::surfaces_of_parts_run_by_themselves ( check& report ) {

	bodies_bench bench;
	lathe::conveyor_3d belt;

	bodies_bench_start ( bench );
	belt.speed = { 1.0f, 0.0f, 0.0f };

	world::entity frame = surfaces_slab ( bench.game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 4.0f );
	world::entity side = surfaces_slab ( bench.game, 0.0, 0.0, 5.0, 40.0f, 1.0f, 4.0f );
	lathe::rigid_body_3d still;

	still.kind = lathe::BODY_STATIC;
	surfaces_give ( bench.game, frame, bench.game.types.rigid_body_3d, &still, sizeof ( still ) );
	world::world_write ( bench.game, side, bench.game.types.collider_3d ) [ __builtin_offsetof ( lathe::collider_3d, part ) ] = 1;
	world::hierarchy_set_parent ( bench.game, side, frame, 0 );
	surfaces_give ( bench.game, side, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );

	world::entity rides = bodies_solid ( bench.game, 0.0, 0.5, 5.0, TYPES_COLLIDER_BOX, true );
	world::entity stays = bodies_solid ( bench.game, 0.0, 0.5, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_run ( bench, 120 );
	report.close ( surfaces_speed ( bench.game, rides ).x, 1.0, 0.001, "a belt that is one part of a body carries what is on that part" );
	report.close ( bodies_where ( bench.game, stays ).x, 0.0, 0.001, "and the body's other part does not" );

}

void tests::surfaces_let_bodies_up_and_hold_them ( check& report ) {

	bodies_bench bench;
	lathe::one_way_3d open;

	bodies_bench_start ( bench );

	world::entity floor = surfaces_slab ( bench.game, 0.0, 2.0, 0.0, 40.0f, 0.2f, 40.0f );
	world::entity high = bodies_solid ( bench.game, 0.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity low = bodies_solid ( bench.game, 5.0, 0.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity across = bodies_solid ( bench.game, -25.0, 2.2, 5.0, TYPES_COLLIDER_SPHERE, true );

	surfaces_give ( bench.game, floor, bench.game.types.one_way_3d, &open, sizeof ( open ) );
	surfaces_throw ( bench.game, high, { 0.0f, 9.0f, 0.0f } );
	surfaces_throw ( bench.game, low, { 0.0f, 6.3f, 0.0f } );
	surfaces_throw ( bench.game, across, { 15.0f, 1.0f, 0.0f } );
	bodies_run ( bench, 20 );
	report.close ( bodies_where ( bench.game, high ).y, 3.0 - 9.81 * 3240.0 / 57600.0, 0.001, "a box thrown from below passes through as if the ground were not there" );
	bodies_run ( bench, 100 );
	report.close ( bodies_where ( bench.game, high ).y, 2.6, 0.005, "and lands on top" );
	report.expect ( bodies_where ( bench.game, low ).y < -1.0, "one that turns back halfway through falls out again" );
	report.expect ( bodies_where ( bench.game, across ).y < 0.0, "and a ball from the side goes through" );
	open.open = { 0.0f, -1.0f, 0.0f };
	surfaces_give ( bench.game, floor, bench.game.types.one_way_3d, &open, sizeof ( open ) );

	world::entity above = bodies_solid ( bench.game, 10.0, 4.0, 0.0, TYPES_COLLIDER_BOX, true );

	bodies_run ( bench, 90 );
	report.expect ( bodies_where ( bench.game, above ).y < 0.0, "turned over it holds from below and drops from above" );

}

void tests::surfaces_hold_fast_bodies ( check& report ) {

	bodies_bench bench;
	lathe::one_way_3d open;

	bodies_bench_start ( bench );

	world::entity floor = surfaces_slab ( bench.game, 0.0, 0.0, 0.0, 40.0f, 0.1f, 40.0f );
	world::entity down = bodies_solid ( bench.game, 0.0, 5.0, 0.0, TYPES_COLLIDER_BOX, true );
	world::entity up = bodies_solid ( bench.game, 5.0, -5.0, 0.0, TYPES_COLLIDER_BOX, true );

	surfaces_give ( bench.game, floor, bench.game.types.one_way_3d, &open, sizeof ( open ) );
	surfaces_throw ( bench.game, down, { 0.0f, -200.0f, 0.0f } );
	surfaces_throw ( bench.game, up, { 0.0f, 200.0f, 0.0f } );
	bodies_run ( bench, 6 );
	report.expect ( bodies_where ( bench.game, up ).y > 10.0, "at two hundred meters a second it still lets a body up" );
	bodies_run ( bench, 114 );
	report.close ( bodies_where ( bench.game, down ).y, 0.55, 0.01, "and catches one coming down" );

}

void tests::surfaces_work_in_the_plane_and_on_tiles ( check& report ) {

	bodies_bench bench;
	lathe::one_way_2d open;
	lathe::conveyor_2d belt;
	lathe::tile_map_2d map;
	double place [ 2 ] = { };
	const double corner [ 3 ] = { 100.0, 0.0, 0.0 };

	bodies_bench_start ( bench );
	belt.speed = { -2.0f, 0.0f };

	world::entity slab = surfaces_slab_flat ( bench.game, 0.0, 0.0, 40.0f, 0.2f );
	world::entity tiles = world::world_create ( bench.game );
	world::entity crate = bodies_flat ( bench.game, 0.0, -2.0, TYPES_COLLIDER_BOX, true );
	world::entity other = bodies_flat ( bench.game, 101.5, -2.0, TYPES_COLLIDER_BOX, true );

	map.width = 4;
	map.height = 1;
	map.solid = true;

	surfaces_give ( bench.game, tiles, bench.game.types.position, corner, sizeof ( corner ) );
	surfaces_give ( bench.game, tiles, bench.game.types.tile_map_2d, &map, sizeof ( map ) );
	surfaces_give ( bench.game, tiles, bench.game.types.one_way_2d, &open, sizeof ( open ) );
	surfaces_give ( bench.game, slab, bench.game.types.one_way_2d, &open, sizeof ( open ) );
	surfaces_give ( bench.game, slab, bench.game.types.conveyor_2d, &belt, sizeof ( belt ) );

	for ( int32_t x = 0; x < 4; x++ )
		play::tiling_set ( bench.game, tiles, x, 0, 1 );

	surfaces_throw ( bench.game, crate, { 0.0f, 9.0f, 0.0f } );
	surfaces_throw ( bench.game, other, { 0.0f, 10.0f, 0.0f } );
	bodies_run ( bench, 180 );
	stock::bytes_copy ( place, world::world_read ( bench.game, crate, bench.game.types.position_2d ), sizeof ( place ) );
	report.close ( place [ 1 ], 0.6, 0.005, "a crate comes up through a one-way belt and stands on it" );
	report.expect ( place [ 0 ] < -2.0, "and is carried to the left" );
	stock::bytes_copy ( place, world::world_read ( bench.game, other, bench.game.types.position_2d ), sizeof ( place ) );
	report.expect ( place [ 1 ] > 0.0, "one-way tiles hold what came up through them" );

}

void tests::surfaces_carry_and_drop_walkers ( check& report ) {

	const int32_t rates [ 3 ] = { 30, 128, 1000 };

	for ( int32_t r = 0; r < 3; r++ ) {

		bodies_bench bench;
		lathe::conveyor_3d belt;
		lathe::one_way_3d open;
		int32_t second = rates [ r ];

		moving_start ( bench, 1.0 / static_cast < double > ( second ) );
		belt.speed = { 2.0f, 0.0f, 0.0f };

		world::entity slab = surfaces_slab ( bench.game, 3.0, -0.4, 0.0, 8.0f, 1.0f, 4.0f );
		world::entity shelf = surfaces_slab ( bench.game, 0.0, 0.7, 10.0, 4.0f, 0.2f, 4.0f );
		world::entity rider = moving_walker ( bench.game, 0.0, 0.1, 0.0 );
		world::entity climber = moving_walker ( bench.game, 0.0, 0.0, 10.0 );
		lathe::walker who = moving_read ( bench.game, climber );

		surfaces_give ( bench.game, slab, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );
		surfaces_give ( bench.game, shelf, bench.game.types.one_way_3d, &open, sizeof ( open ) );
		bodies_run ( bench, second );
		report.close ( bodies_where ( bench.game, rider ).x, 2.0 - 4.0 / 100.0, 0.001, "a belt carries a walker once its legs have taken on the speed, alike at every tick rate" );
		report.close ( static_cast < double > ( moving_read ( bench.game, rider ).velocity.x ), 0.0, 0.0001, "who stands still on it" );
		who = moving_read ( bench.game, climber );
		who.jump = true;
		surfaces_give ( bench.game, climber, bench.game.types.walker, &who, sizeof ( who ) );
		bodies_run ( bench, second );
		report.close ( bodies_where ( bench.game, climber ).y, 0.8, 0.001, "a walker jumps up through one-way ground and stands on it" );
		who = moving_read ( bench.game, climber );
		who.drop = true;
		surfaces_give ( bench.game, climber, bench.game.types.walker, &who, sizeof ( who ) );
		bodies_run ( bench, second );
		report.close ( bodies_where ( bench.game, climber ).y, 0.0, 0.001, "and drops through it when it asks to" );

	}

}

void tests::surfaces_give_the_same_bits_when_rebuilt ( check& report ) {

	bodies_bench bench;
	lathe::conveyor_3d belt;
	lathe::conveyor_3d plate;
	lathe::one_way_3d open;
	world::snapshot halfway;

	bodies_bench_start ( bench );
	belt.speed = { 1.5f, 0.0f, 0.5f };
	plate.speed = { };
	plate.turn = -70.0f;

	world::entity slab = surfaces_slab ( bench.game, -4.0, -0.5, 0.0, 8.0f, 1.0f, 8.0f );
	world::entity disc = surfaces_slab ( bench.game, 4.0, -0.5, 0.0, 8.0f, 1.0f, 8.0f );
	world::entity shelf = surfaces_slab ( bench.game, 0.0, 3.0, 0.0, 6.0f, 0.2f, 6.0f );

	surfaces_give ( bench.game, slab, bench.game.types.conveyor_3d, &belt, sizeof ( belt ) );
	surfaces_give ( bench.game, disc, bench.game.types.conveyor_3d, &plate, sizeof ( plate ) );
	surfaces_give ( bench.game, shelf, bench.game.types.one_way_3d, &open, sizeof ( open ) );

	for ( int32_t i = 0; i < 24; i++ )
		surfaces_throw ( bench.game, bodies_solid ( bench.game, ( i % 6 ) * 1.3 - 3.2, 0.6 + ( i / 6 ) * 1.4, ( i % 4 ) * 1.1 - 1.6, static_cast < uint32_t > ( i % 5 ), true ), { 0.0f, static_cast < float > ( i % 3 ) * 4.0f, 0.0f } );

	bodies_run ( bench, 90 );
	world::snapshot_take ( bench.game, halfway );
	bodies_run ( bench, 180 );

	uint64_t first = bodies_hash ( bench.game );

	world::snapshot_restore ( bench.game, halfway );
	bodies_run ( bench, 180 );
	report.expect ( bodies_hash ( bench.game ) == first, "played again from a snapshot, belts and one-way ground do the same to the bit" );
	report.expect ( first == SURFACES_SCENE_HASH, stock::writer ( ).add ( "and on every system and build, " ).hex ( first, 16 ).get ( ) );

}

void tests::surfaces_are_made_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	stock::list < stock::vector3d > lines;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	int32_t steps = bench.doc.at;
	workshop::action_result belt = workshop::actions_command ( registry, at, "surface_add" );
	workshop::action_result shelf = workshop::actions_command ( registry, at, "surface_add kind=one_way flat=true" );

	if ( !report.expect ( belt.fine && shelf.fine, belt.message.get ( ) ) )
		return;

	world::entity slab = world::scenes_find ( bench.game, workshop::actions_id ( belt.value.get ( ) ) );
	world::entity ledge = world::scenes_find ( bench.game, workshop::actions_id ( shelf.value.get ( ) ) );

	report.expect ( bench.doc.at == steps + 2, "each in one step" );
	report.expect ( world::world_has ( bench.game, slab, bench.game.types.conveyor_3d ) && world::world_has ( bench.game, slab, bench.game.types.collider_3d ), "a conveyor has a collider" );
	report.expect ( world::world_has ( bench.game, ledge, bench.game.types.one_way_2d ) && world::world_has ( bench.game, ledge, bench.game.types.position_2d ), "flat ground is made in the 2D world" );
	report.expect ( play::surface_lines ( bench.game, slab, false, lines ) && lines.count ( ) == 10, "a conveyor draws one arrow" );
	report.close ( lines [ 0 ].y, 0.125, 0.0001, "on top of its collider" );
	report.expect ( play::surface_lines ( bench.game, ledge, true, lines ) && lines.count ( ) == 6, "one-way ground draws one too" );
	report.close ( lines [ 1 ].y - lines [ 0 ].y, 1.5, 0.0001, "toward the side that holds" );

	workshop::action_result crate = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" );

	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "surface_add id=" ).add ( crate.value ).get ( ) ).fine && world::world_has ( bench.game, world::scenes_find ( bench.game, workshop::actions_id ( crate.value.get ( ) ) ), bench.game.types.collider_3d ), "a shown cube gets a collider that fits" );

}

void tests::surfaces_tests ( suite& into ) {

	into.add ( "surfaces_carry_what_lies_on_them", surfaces_carry_what_lies_on_them );
	into.add ( "surfaces_wake_and_stop_what_they_carry", surfaces_wake_and_stop_what_they_carry );
	into.add ( "surfaces_turn_what_lies_on_them", surfaces_turn_what_lies_on_them );
	into.add ( "surfaces_of_parts_run_by_themselves", surfaces_of_parts_run_by_themselves );
	into.add ( "surfaces_let_bodies_up_and_hold_them", surfaces_let_bodies_up_and_hold_them );
	into.add ( "surfaces_hold_fast_bodies", surfaces_hold_fast_bodies );
	into.add ( "surfaces_work_in_the_plane_and_on_tiles", surfaces_work_in_the_plane_and_on_tiles );
	into.add ( "surfaces_carry_and_drop_walkers", surfaces_carry_and_drop_walkers );
	into.add ( "surfaces_give_the_same_bits_when_rebuilt", surfaces_give_the_same_bits_when_rebuilt );
	into.add ( "surfaces_are_made_by_an_action", surfaces_are_made_by_an_action );

}