#include "tests/guessing_tests/guessing_tests.h"
#include "play/probing/probing.h"
#include "world/commands/commands.h"
#include "world/events/events.h"
#include "world/queries/queries.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

bool tests::guessing_bench::open ( check& report ) {

	net::sim_settings rough;

	rough.delay = 100000000ll;
	rough.jitter = 10000000ll;
	rough.loss = 0.02f;
	rough.seed = 911;

	if ( !report.expect ( prediction_open ( match, &rough, 2.0 ), "a server and a client connect through 100 ms each way" ) )
		return false;

	server.session = &match.authority;
	client.session = &match.player;
	client.client = true;

	match.server_plan.systems [ world::schedule_find ( match.server_plan, "test_fire" ) ].off = true;

	for ( int32_t side = 0; side < 2; side++ ) {

		world::schedule& plan = side == 0 ? match.server_plan : match.client_plan;
		world::system_record fire;
		world::system_record hear;

		fire.name = stock::text ( "guessing_fire" );
		fire.run = guessing_fire;
		fire.given = side == 0 ? &server : &client;
		hear.name = stock::text ( "guessing_hear" );
		hear.run = guessing_hear;
		hear.given = fire.given;
		hear.when = world::phase::AFTER_TICK;
		world::schedule_add ( plan, fire );
		world::schedule_add ( plan, hear );
		hear.name = stock::text ( "guessing_hear_early" );
		hear.when = world::phase::TICK;
		world::schedule_add ( plan, hear );

		if ( !report.expect ( world::schedule_build ( plan ), plan.problem.get ( ) ) )
			return false;

	}

	runner = prediction_target ( match, -6.0, 12.0, 8.0f, 6.0f );
	idle ( PREDICTION_RATE * 2 );

	return true;

}

void tests::guessing_bench::idle ( int32_t ticks ) {

	for ( int32_t t = 0; t < ticks; t++ )
		prediction_step ( match, lathe::input ( ) );

}

void tests::guessing_bench::shoot ( ) {

	net::pose_sample seen;

	if ( net::interpolator_sample ( match.player.poses, net::ids_net ( match.authority.replicas.ids, runner ), match.player.view_time, seen ) )
		prediction_step ( match, prediction_shot ( match, seen ) );

}

void tests::guessing_fire ( world::system_context& context ) {

	world::world& in = *context.in;
	const guessing_side& side = *static_cast < const guessing_side* > ( context.record->given );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;

	world::query_add ( all, in.types.net_input, world::query_access::READ );
	world::query_add ( all, in.types.net_entity, world::query_access::READ );
	world::query_add ( all, in.types.position, world::query_access::READ );

	while ( !side.silent && world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			const lathe::net_input& given = reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ r ];
			const lathe::net_entity& tag = reinterpret_cast < const lathe::net_entity* > ( chunk.arrays [ 1 ] ) [ r ];
			const double* place = reinterpret_cast < const double* > ( chunk.arrays [ 2 ] ) + static_cast < int64_t > ( r ) * 3;
			const float from [ 3 ] = { static_cast < float > ( place [ 0 ] ), static_cast < float > ( place [ 1 ] ) + 1.0f, static_cast < float > ( place [ 2 ] ) };
			const float toward [ 3 ] = { stock::sin ( given.aim.x ), 0.0f, stock::cos ( given.aim.x ) };
			lathe::probe line = play::probing_line ( from, toward, 100.0f, 0xFFFFFFFFu, world::entity ( ) );
			lathe::hit hit;

			stock::bytes_copy ( &line.seer, &chunk.ids [ r ], 8 );

			if ( ( given.pressed & 1u ) == 0 || ( side.client ? net::client_side_probe : net::server_side_probe ) ( side.session, in, line, &hit, nullptr, 1 ) == 0 )
				continue;

			guessing_strike strike;

			stock::bytes_copy ( &strike.who, &hit.what, 8 );
			strike.target = tag.owner;
			strike.far = hit.distance;
			world::commands_emit ( *context.commands, world::types_find ( in.types, "test::strike" ), &strike, sizeof ( guessing_strike ) );

		}

	}

}

void tests::guessing_hear ( world::system_context& context ) {

	world::world& in = *context.in;
	guessing_side& side = *static_cast < guessing_side* > ( context.record->given );
	int64_t tick = side.client ? static_cast < net::client_side* > ( side.session )->tick : 0;
	int32_t count = 0;
	const guessing_strike* strikes = reinterpret_cast < const guessing_strike* > ( world::events_read ( in, world::types_find ( in.types, "test::strike" ), count ) );

	if ( side.client && static_cast < net::client_side* > ( side.session )->events.muted )
		return;

	for ( int32_t i = 0; i < count; i++ ) {

		side.strikes++;
		side.guesses += strikes [ i ].guess > 0 ? 1 : 0;
		side.guessed_at = tick;

	}

	const lathe::guess_answer* answers = reinterpret_cast < const lathe::guess_answer* > ( world::events_read ( in, in.types.guess_answer, count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		side.right += answers [ i ].right ? 1 : 0;
		side.wrong += answers [ i ].right ? 0 : 1;
		side.answered_at = tick;

	}

}

void tests::a_hit_shows_at_once_and_is_confirmed ( check& report ) {

	guessing_bench bench;

	if ( !bench.open ( report ) )
		return;

	const stock::list < net::guess_note >& notes = bench.match.player.events.guesses.notes;
	int64_t fired = bench.match.player.tick + 1;

	bench.match.player.events.guesses.noting = true;

	bench.shoot ( );
	report.expect ( bench.client.guesses == 1 && bench.client.guessed_at == fired, "the client hears its hit in the tick it fired, marked as a guess" );
	report.expect ( bench.client.right + bench.client.wrong == 0, "with no answer yet" );
	report.expect ( notes.count ( ) == 1 && notes [ 0 ].tick == fired && notes [ 0 ].ruling == net::guess_ruling::WAITING, "and the editor lists it as waiting" );
	bench.idle ( PREDICTION_RATE );
	report.expect ( bench.client.right == 1 && bench.client.wrong == 0, "the server lands the same hit and confirms it" );
	report.expect ( bench.client.answered_at - fired >= 12 && bench.client.answered_at - fired < 24, stock::text ( stock::writer ( ).add ( "about a 200 ms round trip later: " ).number ( bench.client.answered_at - fired ).add ( " ticks of 15.6 ms" ).get ( ) ).get ( ) );

	for ( int32_t round = 0; round < 9; round++ ) {

		bench.shoot ( );
		bench.idle ( 20 );

	}

	bench.idle ( PREDICTION_RATE );
	report.same ( bench.server.strikes, 10, "the server lands all ten hits" );
	report.expect ( bench.client.strikes == 10 && bench.client.guesses == 10 && bench.client.right == 10, "and the client heard each once" );
	report.expect ( bench.match.player.events.guesses.open.empty ( ), "with none left waiting" );
	report.expect ( notes.count ( ) == 10 && notes [ 9 ].ruling == net::guess_ruling::CONFIRMED && notes [ 0 ].answered - fired >= 12 && notes [ 0 ].answered - fired < 24, "and all ten listed as confirmed, a round trip after they were shown" );

}

void tests::a_wrong_guess_is_withdrawn_and_counted ( check& report ) {

	guessing_bench bench;

	if ( !bench.open ( report ) )
		return;

	const stock::list < net::guess_note >& notes = bench.match.player.events.guesses.notes;

	bench.match.player.events.guesses.noting = true;
	bench.server.silent = true;
	bench.shoot ( );
	bench.idle ( PREDICTION_RATE );
	report.expect ( bench.client.guesses == 1 && bench.client.wrong == 1 && bench.client.right == 0, "a hit the server does not land is withdrawn" );
	report.same ( static_cast < int32_t > ( bench.match.player.events.guesses.wrong ), 1, "and counted" );
	report.expect ( bench.client.answered_at - bench.client.guessed_at < 32, "as soon as the server is past that tick" );
	report.expect ( notes.count ( ) == 1 && notes [ 0 ].ruling == net::guess_ruling::WITHDRAWN, "and listed as withdrawn" );

}

void tests::a_hit_the_client_missed_comes_from_the_server ( check& report ) {

	guessing_bench bench;

	if ( !bench.open ( report ) )
		return;

	const stock::list < net::guess_note >& notes = bench.match.player.events.guesses.notes;

	bench.match.player.events.guesses.noting = true;
	bench.client.silent = true;
	bench.shoot ( );
	bench.idle ( PREDICTION_RATE );
	report.expect ( bench.client.strikes == 1 && bench.client.guesses == 0, "a hit only the server landed arrives as its own, with no guess number" );
	report.expect ( bench.client.right + bench.client.wrong == 0, "and answers nothing" );
	report.expect ( notes.count ( ) == 1 && notes [ 0 ].ruling == net::guess_ruling::SENT && notes [ 0 ].answered > notes [ 0 ].tick, "and is listed as one the client had not guessed" );

}

void tests::guessing_tests ( suite& into ) {

	into.add ( "a_hit_shows_at_once_and_is_confirmed", a_hit_shows_at_once_and_is_confirmed );
	into.add ( "a_wrong_guess_is_withdrawn_and_counted", a_wrong_guess_is_withdrawn_and_counted );
	into.add ( "a_hit_the_client_missed_comes_from_the_server", a_hit_the_client_missed_comes_from_the_server );

}