#include "tests/schedule_tests/schedule_tests.h"
#include "tests/world_tests/world_tests.h"
#include "world/commands/commands.h"
#include "world/events/events.h"
#include "world/ordering/ordering.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/numbers/random/random.h"
#include "stock/memory/bytes/bytes.h"

void tests::schedule_nothing ( world::system_context& context ) {

}

void tests::schedule_spawn ( world::system_context& context ) {

	schedule_probe* probe = static_cast < schedule_probe* > ( context.record->given );
	const int32_t bump [ 2 ] = { 1, 0 };

	for ( int32_t i = 0; i < 3; i++ )
		world::commands_create ( *context.commands, &probe->health, 1 );

	world::commands_emit ( *context.commands, probe->bump, bump, 8 );

}

void tests::schedule_count ( world::system_context& context ) {

	schedule_probe* probe = static_cast < schedule_probe* > ( context.record->given );

	probe->seen = world::query_count ( *context.in, probe->everything );
	world::events_read ( *context.in, probe->bump, probe->events );

}

void tests::schedule_mix ( world::system_context& context ) {

	schedule_mixer* mixer = static_cast < schedule_mixer* > ( context.record->given );
	world::query_walk walk;
	world::query_chunk chunk;
	float last = 0.0f;

	while ( world::query_next ( *context.in, mixer->rows, walk, chunk ) ) {

		float* written = reinterpret_cast < float* > ( chunk.arrays [ 0 ] );
		const float* read = reinterpret_cast < const float* > ( chunk.arrays [ 1 ] );

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			written [ r ] = written [ r ] * 0.5f + read [ r ] * 0.25f + mixer->salt;
			last = written [ r ];

		}

	}

	world::query_finish ( *context.in, mixer->rows );
	world::commands_set ( *context.commands, mixer->poke, mixer->writes, &last, 4 );

}

world::system_record tests::schedule_test_system ( const char* name, world::phase when, int32_t module, world::system_run run, void* given ) {

	world::system_record made;

	made.name = stock::text ( name );
	made.when = when;
	made.module = module;
	made.run = run;
	made.given = given;

	return made;

}

uint64_t tests::schedule_test_hash ( world::world& in ) {

	uint64_t hash = 0;

	for ( const world::table& rows : in.tables ) {

		for ( int32_t c = 0; c < rows.chunks.count ( ); c++ ) {

			const world::table_chunk& chunk = rows.chunks [ c ];

			hash = stock::hash_bytes ( world::table_entities ( rows, c ), static_cast < int64_t > ( chunk.rows ) * 8, hash );

			for ( const world::table_column& column : rows.columns )
				hash = stock::hash_bytes ( chunk.memory + column.offset, static_cast < int64_t > ( column.size ) * chunk.rows, hash );

		}

	}

	return hash;

}

void tests::schedule_orders_by_constraints_then_module_then_declaration ( check& report ) {

	world::schedule plan;
	world::system_record a = schedule_test_system ( "a", world::phase::TICK, 0, schedule_nothing, nullptr );
	world::system_record b = schedule_test_system ( "b", world::phase::TICK, 0, schedule_nothing, nullptr );
	world::system_record c = schedule_test_system ( "c", world::phase::TICK, 0, schedule_nothing, nullptr );
	world::system_record d = schedule_test_system ( "d", world::phase::TICK, 1, schedule_nothing, nullptr );
	world::system_record e = schedule_test_system ( "e", world::phase::TICK, 1, schedule_nothing, nullptr );
	world::system_record f = schedule_test_system ( "f", world::phase::FRAME, 0, schedule_nothing, nullptr );

	c.before.push ( stock::text ( "a" ) );
	e.before.push ( stock::text ( "b" ) );
	world::schedule_add ( plan, a );
	world::schedule_add ( plan, b );
	world::schedule_add ( plan, c );
	world::schedule_add ( plan, d );
	world::schedule_add ( plan, e );
	world::schedule_add ( plan, f );

	if ( !report.expect ( world::schedule_build ( plan ), plan.problem.get ( ) ) )
		return;

	const stock::list < int32_t >& tick = plan.order [ static_cast < int32_t > ( world::phase::TICK ) ];
	const int32_t wanted [ 5 ] = { 2, 0, 3, 4, 1 };
	bool same = tick.count ( ) == 5;

	for ( int32_t i = 0; i < 5 && same; i++ )
		same = tick [ i ] == wanted [ i ];

	report.expect ( same, "constraints first, then the lower module, then the order of declaration: c a d e b" );
	report.expect ( plan.order [ static_cast < int32_t > ( world::phase::FRAME ) ].count ( ) == 1 && plan.order [ static_cast < int32_t > ( world::phase::INPUT ) ].empty ( ), "each phase holds its own systems" );

}

void tests::schedule_refuses_bad_constraints ( check& report ) {

	auto refused = [ ] ( const char* first_before, const char* second_before, bool other_phase, bool twice ) {

		world::schedule plan;
		world::system_record x = schedule_test_system ( "x", world::phase::TICK, 0, schedule_nothing, nullptr );
		world::system_record y = schedule_test_system ( twice ? "x" : "y", other_phase ? world::phase::FRAME : world::phase::TICK, 0, schedule_nothing, nullptr );

		if ( first_before )
			x.before.push ( stock::text ( first_before ) );

		if ( second_before )
			y.before.push ( stock::text ( second_before ) );

		world::schedule_add ( plan, x );
		world::schedule_add ( plan, y );

		return !world::schedule_build ( plan ) && !plan.problem.empty ( );

	};

	report.expect ( refused ( "nobody", nullptr, false, false ), "a constraint naming no system" );
	report.expect ( refused ( "y", "x", false, false ), "constraints that form a loop" );
	report.expect ( refused ( "y", nullptr, true, false ), "a constraint across phases" );
	report.expect ( refused ( nullptr, nullptr, false, true ), "two systems with one name" );
	report.expect ( !refused ( "y", nullptr, false, false ), "and a good constraint builds" );

}

void tests::schedule_applies_commands_between_phases ( check& report ) {

	world::world game;

	world::world_start ( game );

	world_test_types types = world_test_register ( game );
	schedule_probe spawner;
	schedule_probe early;
	schedule_probe late;
	schedule_probe* probes [ 3 ] = { &spawner, &early, &late };

	for ( schedule_probe* probe : probes ) {

		probe->health = types.health;
		probe->bump = types.bump;
		world::query_add ( probe->everything, types.health, world::query_access::READ );

	}

	world::schedule plan;
	world::system_record spawn = schedule_test_system ( "spawn", world::phase::TICK, 0, schedule_spawn, &spawner );
	world::system_record look = schedule_test_system ( "look", world::phase::TICK, 0, schedule_count, &early );
	world::system_record after = schedule_test_system ( "after", world::phase::AFTER_TICK, 0, schedule_count, &late );

	look.after.push ( stock::text ( "spawn" ) );
	world::schedule_add ( plan, look );
	world::schedule_add ( plan, spawn );
	world::schedule_add ( plan, after );
	report.expect ( world::schedule_tick ( plan, game, nullptr ), plan.problem.get ( ) );
	report.expect ( early.seen == 0 && late.seen == 3, "entities made by commands appear at the end of their phase, not during it" );
	report.expect ( early.events == 0 && late.events == 1, "and events written in one phase are read in the next" );
	world::schedule_tick ( plan, game, nullptr );
	report.expect ( late.seen == 6 && late.events == 1, "every tick does the same" );

}

void tests::schedule_on_jobs_matches_one_by_one ( check& report ) {

	auto run = [ & ] ( jobs::pool* on, uint64_t& hash ) {

		world::world game;
		world::schedule plan;
		schedule_mixer mixers [ SCHEDULE_TEST_SYSTEMS ];
		int32_t parts [ 6 ] = { };
		const char* names [ 6 ] = { "fa", "fb", "fc", "fd", "fe", "ff" };
		const char* systems [ SCHEDULE_TEST_SYSTEMS ] = { "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11" };
		stock::text why;

		world::world_start ( game );

		for ( int32_t i = 0; i < 6; i++ ) {

			world::type_record part;

			part.name = stock::text ( names [ i ] );
			part.size = 4;
			part.align = 4;
			part.fields.push ( world::field_make ( "value", world::field_kind::FLOAT32, 0 ) );
			world::types_add ( game.types, part, parts [ i ], why );

		}

		stock::random_state random = stock::random_seeded ( 12 );
		stock::list < world::entity > made;

		for ( int32_t i = 0; i < SCHEDULE_TEST_ROWS; i++ ) {

			world::entity one = world::world_create_with ( game, parts, 6 );

			for ( int32_t p = 0; p < 6; p++ ) {

				float value = stock::random_between ( random, -1.0f, 1.0f );

				stock::bytes_copy ( world::world_write ( game, one, parts [ p ] ), &value, 4 );

			}

			made.push ( one );

		}

		for ( int32_t k = 0; k < SCHEDULE_TEST_SYSTEMS; k++ ) {

			schedule_mixer& mixer = mixers [ k ];
			world::system_record record = schedule_test_system ( systems [ k ], world::phase::TICK, 0, schedule_mix, &mixer );

			mixer.writes = parts [ k % 6 ];
			mixer.reads = parts [ ( k + 3 ) % 6 ];
			mixer.salt = static_cast < float > ( k ) * 0.01f;
			mixer.poke = made [ k * 7 ];
			world::query_add ( mixer.rows, mixer.writes, world::query_access::WRITE );
			world::query_add ( mixer.rows, mixer.reads, world::query_access::READ );
			record.writes.push ( mixer.writes );
			record.reads.push ( mixer.reads );
			world::schedule_add ( plan, record );

		}

		bool fine = true;

		for ( int32_t t = 0; t < 30 && fine; t++ )
			fine = world::schedule_tick ( plan, game, on );

		hash = schedule_test_hash ( game );

		return fine;

	};

	jobs::pool workers;
	uint64_t alone = 0;
	uint64_t shared = 0;

	report.expect ( workers.start ( 8 ), "a pool of eight starts" );
	report.expect ( run ( nullptr, alone ) && run ( &workers, shared ), "thirty ticks of twelve systems run both ways" );
	workers.stop ( );
	report.expect ( alone == shared && alone != 0, "running on eight workers gives exactly the world running one system at a time gives" );

}

void tests::schedule_says_what_each_system_waits_for ( check& report ) {

	world::world game;
	world::schedule plan;

	world::world_start ( game );

	int32_t place = game.types.position;
	int32_t turn = game.types.rotation;
	const char* names [ 5 ] = { "move", "spin", "look", "alone", "last" };

	for ( int32_t i = 0; i < 5; i++ ) {

		world::system_record one = schedule_test_system ( names [ i ], world::phase::TICK, 0, schedule_nothing, nullptr );

		if ( i == 0 || i == 4 )
			one.writes.push ( place );

		if ( i == 1 )
			one.writes.push ( turn );

		if ( i == 2 )
			one.reads.push ( place );

		if ( i == 1 )
			one.after.push ( stock::text ( "move" ) );

		world::schedule_add ( plan, one );

	}

	stock::list < world::order_row > rows;

	world::ordering_read ( plan, game, world::phase::TICK, rows );
	report.expect ( rows.empty ( ), "an order that is not built yet has no rows" );

	if ( !report.expect ( world::schedule_build ( plan ), plan.problem.get ( ) ) )
		return;

	world::ordering_read ( plan, game, world::phase::TICK, rows );

	if ( !report.same ( rows.count ( ), 5, "each system of the phase has a row" ) )
		return;

	report.expect ( rows [ 0 ].step == 0 && rows [ 0 ].waits.empty ( ), "the first waits for nothing" );
	report.expect ( rows [ 1 ].step == 0 && rows [ 1 ].waits.count ( ) == 1 && rows [ 1 ].waits [ 0 ].why == world::wait_reason::NAMED, "one named to come after it that shares nothing still runs beside it" );
	report.expect ( rows [ 2 ].step == 1 && rows [ 2 ].waits.count ( ) == 1 && rows [ 2 ].waits [ 0 ].why == world::wait_reason::WRITTEN && rows [ 2 ].waits [ 0 ].types.count ( ) == 1 && rows [ 2 ].waits [ 0 ].types [ 0 ] == place, "one that reads what it writes waits, and says for which component" );
	report.expect ( rows [ 3 ].step == 2 && rows [ 3 ].waits.count ( ) == 3 && rows [ 3 ].waits [ 0 ].why == world::wait_reason::ALONE, "one that says nothing of what it uses runs alone, after all of them" );
	report.expect ( rows [ 4 ].step == 3 && rows [ 4 ].waits.count ( ) == 3 && rows [ 4 ].waits [ 1 ].on == rows [ 2 ].system && rows [ 4 ].waits [ 1 ].why == world::wait_reason::READ, "and one that writes what another reads waits for the reader" );

}

void tests::schedule_tests ( suite& into ) {

	into.add ( "schedule_orders_by_constraints_then_module_then_declaration", schedule_orders_by_constraints_then_module_then_declaration );
	into.add ( "schedule_refuses_bad_constraints", schedule_refuses_bad_constraints );
	into.add ( "schedule_applies_commands_between_phases", schedule_applies_commands_between_phases );
	into.add ( "schedule_says_what_each_system_waits_for", schedule_says_what_each_system_waits_for );
	into.add ( "schedule_on_jobs_matches_one_by_one", schedule_on_jobs_matches_one_by_one );

}