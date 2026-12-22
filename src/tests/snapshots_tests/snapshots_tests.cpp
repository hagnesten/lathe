#include "tests/snapshots_tests/snapshots_tests.h"
#include "world/resources/resources.h"
#include "world/commands/commands.h"
#include "world/events/events.h"
#include "stock/memory/bytes/bytes.h"

void tests::snapshots_build ( world::world& game, world_test_types& types, stock::list < world::entity >& made ) {

	world::world_start ( game );
	types = world_test_register ( game );
	made.clear ( );

	const int32_t both [ 2 ] = { types.health, types.spot };

	for ( int32_t i = 0; i < 1500; i++ ) {

		world::entity one = i % 3 == 0 ? world::world_create_with ( game, both, 2 ) : world::world_create_with ( game, &types.health, 1 );
		float amount = static_cast < float > ( i );

		stock::bytes_copy ( world::world_write ( game, one, types.health ) + 4, &amount, 4 );
		made.push ( one );

	}

	int64_t ticks = 77;

	stock::bytes_copy ( world::resource_add ( game, types.clock ), &ticks, 8 );

}

void tests::snapshots_step ( world::system_context& context ) {

	snapshots_stepper* stepper = static_cast < snapshots_stepper* > ( context.record->given );
	world::query_walk walk;
	world::query_chunk chunk;

	while ( world::query_next ( *context.in, stepper->rows, walk, chunk ) ) {

		float* amounts = reinterpret_cast < float* > ( chunk.arrays [ 0 ] );

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			float amount = 0.0f;

			stock::bytes_copy ( &amount, chunk.arrays [ 0 ] + r * 12 + 4, 4 );
			amount = amount * 0.75f + static_cast < float > ( r % 5 );
			stock::bytes_copy ( chunk.arrays [ 0 ] + r * 12 + 4, &amount, 4 );

		}

		if ( amounts && chunk.count > 4 && stepper->ticks % 3 == 0 )
			world::commands_destroy ( *context.commands, chunk.ids [ 4 ] );

	}

	world::query_finish ( *context.in, stepper->rows );

	if ( stepper->ticks % 2 == 0 )
		world::commands_create ( *context.commands, &stepper->spot, 1 );

	stepper->ticks++;

}

void tests::snapshots_restore_the_world_exactly ( check& report ) {

	world::world game;
	world_test_types types;
	stock::list < world::entity > made;

	snapshots_build ( game, types, made );

	uint64_t before = world::snapshot_hash ( game );
	world::snapshot kept;

	world::snapshot_take ( game, kept );

	for ( int32_t i = 0; i < 1500; i += 9 )
		world::world_destroy ( game, made [ i ] );

	for ( int32_t i = 1; i < 300; i += 7 )
		world::world_add ( game, made [ i ], types.turn );

	int64_t ticks = 5;

	stock::bytes_copy ( world::resource_write ( game, types.clock ), &ticks, 8 );
	report.expect ( world::snapshot_hash ( game ) != before, "changes change the hash" );
	report.expect ( world::snapshot_restore ( game, kept ) && world::snapshot_hash ( game ) == before, "restoring gives back the same hash" );

	bool same = true;

	for ( int32_t i = 0; i < 1500 && same; i++ ) {

		float amount = -1.0f;

		stock::bytes_copy ( &amount, world::world_read ( game, made [ i ], types.health ) + 4, 4 );
		same = amount == static_cast < float > ( i ) && !world::world_has ( game, made [ i ], types.turn );

	}

	stock::bytes_copy ( &ticks, world::resource_read ( game, types.clock ), 8 );
	report.expect ( same && ticks == 77 && world::world_count ( game ) == 1500, "every entity, component and resource is back" );

	world::world twin;
	world_test_types twin_types;
	stock::list < world::entity > twin_made;

	snapshots_build ( twin, twin_types, twin_made );
	report.expect ( world::world_create ( game ) == world::world_create ( twin ), "ids handed out after a restore are the ones the original world would hand out" );

	world::world fresh;

	world::world_start ( fresh );
	world_test_register ( fresh );
	report.expect ( world::snapshot_restore ( fresh, kept ) && world::snapshot_hash ( fresh ) == before, "a snapshot restores into a fresh world with the same types" );

}

void tests::snapshots_hash_only_tick_data ( check& report ) {

	world::world a;
	world::world b;
	world_test_types types;
	world_test_types types_b;
	stock::list < world::entity > made;
	stock::list < world::entity > made_b;
	world::type_record glow;
	int32_t glow_a = TYPES_NONE;
	int32_t glow_b = TYPES_NONE;
	stock::text why;

	snapshots_build ( a, types, made );
	snapshots_build ( b, types_b, made_b );
	glow.name = stock::text ( "glow" );
	glow.clock = world::type_clock::FRAME;
	glow.size = 4;
	glow.align = 4;
	glow.fields.push ( world::field_make ( "level", world::field_kind::FLOAT32, 0 ) );
	world::types_add ( a.types, glow, glow_a, why );
	world::types_add ( b.types, glow, glow_b, why );

	for ( int32_t i = 0; i < 1500; i++ ) {

		uint8_t* cell = world::world_write ( b, made_b [ i ], types_b.health );
		float bright = static_cast < float > ( i );

		cell [ 1 ] = 0xAB;
		cell [ 2 ] = 0xCD;
		cell [ 10 ] = 0xEF;
		world::world_add ( a, made [ i ], glow_a );
		stock::bytes_copy ( world::world_add ( b, made_b [ i ], glow_b ), &bright, 4 );

	}

	report.expect ( world::snapshot_hash ( a ) == world::snapshot_hash ( b ), "padding and frame components never reach the hash" );

	float changed = 0.5f;

	stock::bytes_copy ( world::world_write ( b, made_b [ 700 ], types_b.health ) + 4, &changed, 4 );
	report.expect ( world::snapshot_hash ( a ) != world::snapshot_hash ( b ), "one changed float of tick state does" );

}

void tests::snapshots_hash_only_the_fields_of_events ( check& report ) {

	world::world worlds [ 3 ];
	world::type_record knock;
	int32_t types [ 3 ] = { TYPES_NONE, TYPES_NONE, TYPES_NONE };
	const uint8_t told [ 3 ] [ 8 ] = {

		{ 1, 0, 0, 0, 7, 0, 0, 0 },
		{ 1, 0xAB, 0xCD, 0xEF, 7, 0, 0, 0 },
		{ 1, 0, 0, 0, 8, 0, 0, 0 }

	};
	uint64_t waiting [ 3 ] = { };
	uint64_t arrived [ 3 ] = { };
	stock::text why;
	bool posted = true;

	knock.name = stock::text ( "knock" );
	knock.role = world::type_role::EVENT;
	knock.size = 8;
	knock.align = 4;
	knock.fields.push ( world::field_make ( "loud", world::field_kind::BOOLEAN, 0 ) );
	knock.fields.push ( world::field_make ( "door", world::field_kind::INT32, 4 ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		world::world_start ( worlds [ i ] );
		world::types_add ( worlds [ i ].types, knock, types [ i ], why );
		posted = world::events_post ( worlds [ i ], types [ i ], told [ i ], 8 ) && posted;
		waiting [ i ] = world::snapshot_hash ( worlds [ i ] );
		world::events_advance ( worlds [ i ] );
		arrived [ i ] = world::snapshot_hash ( worlds [ i ] );

	}

	report.expect ( posted, "every world takes its event" );
	report.expect ( waiting [ 0 ] == waiting [ 1 ] && arrived [ 0 ] == arrived [ 1 ], "the bytes between an event's fields never reach the hash" );
	report.expect ( waiting [ 0 ] != waiting [ 2 ] && arrived [ 0 ] != arrived [ 2 ], "a changed field of an event does" );

}

void tests::snapshots_compare_finds_changed_rows ( check& report ) {

	world::world game;
	world_test_types types;
	stock::list < world::entity > made;
	world::snapshot first;
	world::snapshot second;
	world::snapshot_diff found;

	snapshots_build ( game, types, made );
	world::snapshot_take ( game, first );

	const int32_t touched [ 3 ] = { 2, 500, 1001 };

	for ( int32_t i : touched ) {

		float amount = -3.0f;

		stock::bytes_copy ( world::world_write ( game, made [ i ], types.health ) + 4, &amount, 4 );

	}

	world::snapshot_take ( game, second );
	world::snapshot_compare ( game, first, second, found );

	int32_t rows = 0;
	bool health_only = true;

	for ( const world::diff_entry& entry : found.entries ) {

		rows += entry.rows.count ( );
		health_only = health_only && entry.column >= 0 && game.tables [ entry.table ].columns [ entry.column ].type == types.health;

	}

	report.expect ( rows == 3 && health_only && !found.entities_changed && !found.resources_changed, "three written rows show up as three changed cells, nothing else" );

	world::world_destroy ( game, made [ 4 ] );
	world::snapshot_take ( game, second );
	world::snapshot_compare ( game, first, second, found );
	report.expect ( found.entities_changed && !found.entries.empty ( ), "a destroyed entity changes the entity table and the rows" );

}

void tests::snapshots_rewind_and_replay ( check& report ) {

	world::world game;
	world_test_types types;
	stock::list < world::entity > made;
	world::schedule plan;
	snapshots_stepper stepper;
	world::system_record step;
	world::snapshot_ring ring;
	stock::list < uint64_t > hashes;

	snapshots_build ( game, types, made );
	stepper.health = types.health;
	stepper.spot = types.spot;
	world::query_add ( stepper.rows, types.health, world::query_access::WRITE );
	step.name = stock::text ( "step" );
	step.when = world::phase::TICK;
	step.run = snapshots_step;
	step.given = &stepper;
	step.writes.push ( types.health );
	world::schedule_add ( plan, step );
	world::ring_start ( ring, 8 );

	for ( int32_t t = 0; t < 20; t++ ) {

		world::schedule_tick ( plan, game, nullptr );
		ring_push ( ring, game );
		hashes.push ( world::snapshot_hash ( game ) );

	}

	report.expect ( world::ring_back ( ring, 7 ) != nullptr && world::ring_back ( ring, 8 ) == nullptr, "the ring holds the last eight ticks" );

	const world::snapshot* back = world::ring_back ( ring, 5 );

	report.expect ( back && world::snapshot_restore ( game, *back ) && world::snapshot_hash ( game ) == hashes [ 14 ], "rewinding five ticks gives that tick's state" );
	stepper.ticks = 15;
	stepper.rows.last_run = back ? back->tick : 0;

	for ( int32_t t = 15; t < 20; t++ )
		world::schedule_tick ( plan, game, nullptr );

	report.expect ( world::snapshot_hash ( game ) == hashes [ 19 ], "and running the same ticks again reaches the same present" );

}

void tests::snapshots_tests ( suite& into ) {

	into.add ( "snapshots_restore_the_world_exactly", snapshots_restore_the_world_exactly );
	into.add ( "snapshots_hash_only_tick_data", snapshots_hash_only_tick_data );
	into.add ( "snapshots_hash_only_the_fields_of_events", snapshots_hash_only_the_fields_of_events );
	into.add ( "snapshots_compare_finds_changed_rows", snapshots_compare_finds_changed_rows );
	into.add ( "snapshots_rewind_and_replay", snapshots_rewind_and_replay );

}