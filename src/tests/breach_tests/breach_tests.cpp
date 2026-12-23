#include "tests/breach_tests/breach_tests.h"
#include "stock/essentials/bits/bits.h"
#include "tests/driver_tests/driver_tests.h"
#include "program/doing/doing.h"
#include "workshop/playing/playing.h"
#include "world/queries/queries.h"
#include "os/files/folders/folders.h"
#include "os/process/console/console.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/codecs/hashing/hashing.h"

tests::breach_board tests::breach_read_board ( world::world& in ) {

	breach_board board;
	int32_t type = world::types_find ( in.types, "breach::scoreboard" );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	if ( type < 0 )
		return board;

	world::query_add ( all, type, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) && chunk.count > 0 && !board.found ) {

		const uint8_t* cell = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] );

		stock::bytes_copy ( &board.round, cell, 4 );
		stock::bytes_copy ( &board.red, cell + 4, 4 );
		stock::bytes_copy ( &board.blue, cell + 8, 4 );
		stock::bytes_copy ( &board.frags, cell + 16, 4 );
		board.found = true;

	}

	return board;

}

stock::text tests::breach_state_hash ( const net::server_side& server ) {

	const world::world& in = *server.in;
	stock::list < uint32_t > nets;
	uint64_t hash = 0;

	for ( const net::published& one : server.replicas.entities )
		if ( one.alive )
			nets.push ( one.net );

	stock::sort_stable ( nets, [ ] ( uint32_t a, uint32_t b ) {

		return a < b;

	} );

	for ( uint32_t net : nets ) {

		const int32_t* row = server.replicas.by_net.find ( net );
		const net::published& one = server.replicas.entities [ *row ];

		hash = stock::hash_bytes ( &net, 4, hash );

		for ( const net::net_type& type : server.replicas.catalog.types ) {

			const world::type_record* record = world::types_at ( in.types, type.type );
			const uint8_t* cell = world::world_read ( in, one.local, type.type );

			if ( !record || !cell )
				continue;

			hash = stock::hash_bytes ( record->name.get ( ), record->name.size ( ), hash );

			for ( const world::type_range& range : record->ranges )
				hash = stock::hash_bytes ( cell + range.from, range.size, hash );

		}

	}

	return stock::text ( stock::writer ( ).hex ( hash, 16 ).get ( ) );

}

lathe::input tests::breach_bot ( world::world& in, net::client_side& session, int64_t tick, int32_t index, bool firing ) {

	lathe::input out;
	world::entity own = net::client_side_owned ( session );
	int32_t fighter = world::types_find ( in.types, "breach::fighter" );
	const world::type_record* record = world::types_at ( in.types, fighter );

	if ( !own.valid ( ) || !record )
		return out;

	int32_t team_at = -1;
	int32_t alive_at = -1;

	for ( const world::field_record& field : record->fields ) {

		if ( field.name == "team" )
			team_at = field.offset;

		if ( field.name == "alive" )
			alive_at = field.offset;

	}

	const uint8_t* mine = world::world_read ( in, own, fighter );
	double self [ 3 ] = { };
	int32_t team = 0;

	if ( !mine || team_at < 0 || alive_at < 0 || !world::world_read ( in, own, in.types.position ) )
		return out;

	stock::bytes_copy ( &team, mine + team_at, 4 );
	stock::bytes_copy ( self, world::world_read ( in, own, in.types.position ), 24 );

	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	double best = 1.0e9;
	double aim [ 3 ] = { };

	world::query_add ( all, fighter, world::query_access::READ );
	world::query_add ( all, in.types.position, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			const uint8_t* other = static_cast < const uint8_t* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * record->size;
			double place [ 3 ] = { };
			int32_t their_team = 0;

			stock::bytes_copy ( &their_team, other + team_at, 4 );
			stock::bytes_copy ( place, static_cast < const uint8_t* > ( chunk.arrays [ 1 ] ) + static_cast < int64_t > ( r ) * 24, 24 );

			if ( their_team == team || other [ alive_at ] == 0 )
				continue;

			double dx = place [ 0 ] - self [ 0 ];
			double dz = place [ 2 ] - self [ 2 ];
			double distance = dx * dx + dz * dz;

			if ( distance < best ) {

				best = distance;
				aim [ 0 ] = dx;
				aim [ 1 ] = place [ 1 ] - self [ 1 ];
				aim [ 2 ] = dz;

			}

		}

	}

	out.move = { ( tick / 48 + index ) % 2 == 0 ? 0.7f : -0.7f, index % 2 == 0 ? 0.35f : -0.2f };
	out.aim = { team == 0 ? 0.0f : LATHE_PI, 0.0f };

	if ( best < 1.0e8 ) {

		double flat = stock::sqrt ( best );

		out.aim.x = static_cast < float > ( stock::atan2 ( aim [ 0 ], aim [ 2 ] ) );
		out.aim.y = static_cast < float > ( stock::atan2 ( aim [ 1 ] - 0.2, flat ) );
		out.buttons = firing && flat < 30.0 ? BREACH_TESTS_FIRE : 0u;

	}

	if ( ( tick + index * 37 ) % 200 == 0 ) {

		out.buttons |= BREACH_TESTS_JUMP;
		out.pressed |= BREACH_TESTS_JUMP;

	}

	return out;

}

void tests::breach_count ( breach_presses& of, const lathe::input& given ) {

	of.count += stock::bit_count ( ( given.buttons & ~of.held & BREACH_TESTS_FIRE ) | ( given.pressed & BREACH_TESTS_JUMP ) );
	of.held = given.buttons;

}

void tests::breach_bots_agree_on_the_score ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;
	stock::text project;

	if ( !driver_prepare ( "breach_bots_agree_on_the_score", tools, sdk, root ) )
		return;

	if ( !driver_sample ( "breach_bots_agree_on_the_score", "breach/project/breach.project", project ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		program::doing_state state;
		stock::list < stock::text > arguments;
		stock::list < code::module_entry > modules;
		stock::writer opened;
		workshop::network_play playing;
		workshop::network_setup setup;
		stock::text why;

		arguments.push ( stock::text ( "lathe" ) );
		arguments.push ( stock::text ( "--project" ) );
		arguments.push ( project );

		bool fine = program::doing_project ( state, arguments, nullptr, "test", opened ) && state.doc.in;

		if ( !fine && opened.empty ( ) ) {

			opened.add ( "the Breach sample did not open" );

			for ( int32_t i = 0; i < state.built.items.count ( ) && i < 3; i++ )
				opened.add ( i == 0 ? ": " : "; " ).add ( state.built.items [ i ].file ).letter ( ':' ).number ( state.built.items [ i ].line ).add ( ": " ).add ( state.built.items [ i ].message );

		}

		if ( !report.expect ( fine, opened.get ( ) ) ) {

			program::doing_close ( state );
			os::folder_remove_tree ( root );

			return;

		}

		code::live_entries ( *state.live, LIVE_NONE, nullptr, modules );
		setup.clients = BREACH_TESTS_BOTS;
		setup.conditions.delay = 80000000ll;
		setup.conditions.jitter = 10000000ll;
		setup.conditions.loss = 0.02f;
		setup.conditions.seed = 2026;

		if ( report.expect ( workshop::networking_begin ( playing, *state.doc.in, modules, setup, why ), why.get ( ) ) ) {

			int64_t step = static_cast < int64_t > ( playing.served->server.step * 1.0e9 );
			int64_t ticks = step > 0 ? static_cast < int64_t > ( BREACH_TESTS_SECONDS ) * 1000000000ll / step : 0;
			int64_t settle = step > 0 ? static_cast < int64_t > ( BREACH_TESTS_SETTLE ) * 1000000000ll / step : 0;
			bool fine = true;
			breach_presses made [ BREACH_TESTS_BOTS ];
			breach_presses taken [ BREACH_TESTS_BOTS ];
			int64_t counted [ BREACH_TESTS_BOTS ] = { };

			for ( int64_t t = 0; t < ticks + settle && fine; t++ ) {

				fine = net::server_side_tick ( playing.served->server, playing.now );

				for ( int32_t i = 0; i < playing.guests.count ( ); i++ ) {

					match::joined& guest = *playing.guests [ i ];

					if ( guest.session.slot >= 0 )
						breach_count ( taken [ i ], playing.served->server.seats [ guest.session.slot ].last.given );

					lathe::input given = breach_bot ( *guest.play->in, guest.session, t, i, t < ticks );

					net::client_side_update ( guest.session, playing.now, &given );

					for ( counted [ i ] = stock::max ( counted [ i ], guest.session.tick - INPUTS_RING ) + 1; counted [ i ] <= guest.session.tick; counted [ i ]++ )
						if ( const net::input_command* one = net::inputs_at ( guest.session.commands, counted [ i ] ) )
							breach_count ( made [ i ], one->given );

					counted [ i ] = guest.session.tick;

				}

				playing.now += step;

			}

			breach_board truth = breach_read_board ( *playing.served->play.in );
			int32_t agreeing = 0;
			stock::text hash = breach_state_hash ( playing.served->server );
			stock::writer note;

			for ( match::joined* guest : playing.guests ) {

				breach_board seen = breach_read_board ( *guest->play->in );

				agreeing += seen.found && seen.round == truth.round && seen.red == truth.red && seen.blue == truth.blue && seen.frags == truth.frags ? 1 : 0;

			}

			note.add ( "  four bots over 80 ms, jitter and 2% loss for " ).number ( BREACH_TESTS_SECONDS ).add ( " s: round " ).number ( truth.round ).add ( ", red " ).number ( truth.red ).add ( ", blue " ).number ( truth.blue ).add ( ", server state " ).add ( hash ).letter ( '\n' );
			os::console_write ( note.get ( ), note.size ( ) );
			report.expect ( fine, playing.served->server.problem.get ( ) );
			report.same ( net::server_side_clients ( playing.served->server ), 4, "all four bots stay connected" );
			report.expect ( truth.found && truth.frags > 0 && truth.round > 1, stock::text ( stock::writer ( ).add ( "they fight through more than one round: " ).number ( truth.frags ).add ( " frags by round " ).number ( truth.round ).get ( ) ).get ( ) );
			for ( int32_t i = 0; i < BREACH_TESTS_BOTS; i++ )
				report.same ( taken [ i ].count, made [ i ].count, "each press of a bot counts once on the server" );

			report.same ( agreeing, 4, "every client's scoreboard agrees with the server's" );
			report.same ( hash, "5f0de2404cf34101", "the server's replicated state ends in the same bits on every system and build" );

		}

		workshop::networking_end ( playing );
		program::doing_close ( state );

	}

	os::folder_remove_tree ( root );

}

void tests::breach_tests ( suite& into ) {

	into.add ( "breach_bots_agree_on_the_score", breach_bots_agree_on_the_score );

}