#include "tests/repeating_tests/repeating_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "code/loader/host/host.h"
#include "match/repeating/repeating.h"
#include "net/sessions/causes/causes.h"
#include "play/recording/recording.h"
#include "stock/numbers/random/random.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "world/events/events.h"
#include "world/resources/resources.h"

void tests::repeating_removes ( world::system_context& context ) {

	code::module_host& host = *static_cast < code::module_host* > ( context.record->given );
	int32_t count = 0;

	world::events_read ( *context.in, online_request_type ( *context.in ), count );

	if ( count > 0 && host.output.seat_ask )
		host.output.seat_ask ( host.output.rewinder, { lathe::seat_act::REMOVE, 1, "" } );

}

int32_t tests::repeating_entry ( lathe::registry* into ) {

	code::module_host* host = code::module_host_of ( into );
	world::system_record removes;

	online_entry ( into );
	removes.name = stock::text ( "test_removes" );
	removes.run = repeating_removes;
	removes.given = host;
	world::schedule_add ( *host->plan, removes );

	return 0;

}

void tests::repeating_shifts ( world::system_context& context ) {

	world::world& in = *context.in;

	lathe::tick now;

	stock::bytes_copy ( &now, world::resource_read ( in, in.types.tick ), sizeof ( now ) );

	if ( now.number != 100 )
		return;

	for ( int32_t i = 0; i < in.entities.slots.count ( ); i++ ) {

		world::entity one = { static_cast < uint32_t > ( i ), in.entities.slots [ i ].generation };

		if ( in.entities.slots [ i ].alive && world::world_has ( in, one, in.types.position ) )
			world::world_write ( in, one, in.types.position ) [ 0 ] ^= 1;

	}

}

int32_t tests::repeating_changed ( lathe::registry* into ) {

	code::module_host* host = code::module_host_of ( into );
	world::system_record shifts;

	repeating_entry ( into );
	shifts.name = stock::text ( "test_shifts" );
	shifts.run = repeating_shifts;
	world::schedule_add ( *host->plan, shifts );

	return 0;

}

bool tests::repeating_played ( check& report, world::world_replay& tape, match::match_game& game ) {

	online_bench host;
	online_bench guest;
	online_bench* both [ 2 ] = { &host, &guest };
	online_bench* alone = &host;
	int64_t now = 1000000000ll;
	int64_t seen = 0;
	const int32_t nobody = 7;

	if ( !host.open ( report, repeating_entry ) || !guest.open ( report, repeating_entry ) )
		return false;

	host.game.going = host.game.game;

	if ( !report.expect ( match::online_host ( host.game, os::address_loopback ( os::address_family::V4, 0 ), now ), host.game.problem.get ( ) ) )
		return false;

	match::hosted& served = *host.game.served;

	game = host.game.going;
	match::repeating_begin ( tape, served, game );
	tape.reels.push ( world::reel ( ) );
	world::reel_start ( tape.reels [ 0 ], RECORDING_SERVER, *served.play.in );
	guest.ask ( lathe::online_act::JOIN, host.door ( ), nullptr );

	for ( int32_t i = 0; i < 4500; i++ ) {

		bool silent = i >= 400 && i < 2000;

		host.held.keys [ static_cast < int32_t > ( input::devices_key_named ( "D" ) ) ] = ( i / 90 ) % 2 == 0;
		guest.held.keys [ static_cast < int32_t > ( input::devices_key_named ( "W" ) ) ] = ( i / 37 ) % 3 != 0;

		if ( i == 4300 && host.game.player )
			world::events_post ( *host.game.player->session.in, online_request_type ( *host.game.player->session.in ), &nobody, 4 );

		if ( silent )
			online_steps ( &alone, 1, now, 1 );
		else
			online_steps ( both, 2, now, 1 );

		if ( served.server.tick != seen )
			play::recording_state ( tape.reels [ 0 ], served.play, served.server.tick );

		seen = served.server.tick;
		match::repeating_keep ( tape, served, REPEATING_TICKS );

	}

	match::repeating_keep ( tape, served, 1 );

	report.expect ( net::server_side_clients ( served.server ) == 1 && guest.ended ( ) == lathe::NETWORK_END_REMOVED, "a guest joins, is lost, comes back and is removed by the game on the host's request" );

	return report.expect ( world::reel_count ( tape.reels [ 0 ] ) > 500, "and the server's world of every tick is kept" );

}

void tests::a_recorded_match_can_be_run_again ( check& report ) {

	world::world_replay tape;
	match::match_game game;
	int32_t kinds [ 7 ] = { };

	if ( !repeating_played ( report, tape, game ) )
		return;

	for ( const stock::list < uint8_t >& one : tape.causes ) {

		stock::list < net::cause_tick > ticks;

		net::causes_read ( one, ticks );

		for ( const net::cause_tick& tick : ticks )
			for ( const net::cause& each : tick.causes )
				kinds [ static_cast < int32_t > ( each.kind ) ]++;

	}

	report.expect ( kinds [ 0 ] == 3 && kinds [ 1 ] == 1 && kinds [ 2 ] == 1 && kinds [ 4 ] == 1, "three times somebody sat down, one left, one was lost and one asked" );
	report.expect ( kinds [ 3 ] > 500, "and what they pressed is there" );

	world::replay_check done = match::repeating_run ( tape, game );

	report.expect ( done.fine, done.problem.empty ( ) ? "run again without a network the match comes out the same" : done.problem.get ( ) );
	report.same ( done.ticks, world::reel_count ( tape.reels [ 0 ] ), "in every tick" );

	tape.causes.clear ( );
	report.expect ( !match::repeating_run ( tape, game ).fine, "a recording without what the players did is refused" );

}

void tests::a_match_run_again_tells_where_it_differs ( check& report ) {

	world::world_replay tape;
	match::match_game game;

	if ( !repeating_played ( report, tape, game ) )
		return;

	game.modules.clear ( );
	game.modules.push ( repeating_changed );

	world::replay_check done = match::repeating_run ( tape, game );

	report.same ( done.first_bad + 1, 100, "code that moves the players by the smallest step on tick 100 is found there" );
	report.expect ( !done.fine && done.problem.find ( "tick 100: position of 2 entities" ) >= 0, done.problem.get ( ) );

}

void tests::damaged_causes_are_refused ( check& report ) {

	stock::list < net::cause_tick > ticks;
	stock::list < net::cause_tick > read;
	stock::list < uint8_t > bytes;
	stock::random_state random = stock::random_seeded ( 4 );

	for ( int32_t t = 0; t < 40; t++ ) {

		net::cause input;
		net::cause request;
		net::cause late;

		input.kind = net::cause_kind::INPUT;
		input.slot = t % 3;
		input.command.tick = 41 + t + t % 4;
		input.command.view_tick = 30 + t;
		input.command.view_fraction = static_cast < uint16_t > ( t * 1000 );
		input.command.jumped = t % 5 - 2;
		late.kind = net::cause_kind::LATE;
		late.slot = 1;
		late.command.tick = 30 + t;
		request.kind = t % 2 == 0 ? net::cause_kind::REQUEST : net::cause_kind::LENT;
		request.slot = 2;
		request.bytes.push ( static_cast < uint8_t > ( t ) );
		ticks.push ( { 41 + t, { } } );
		ticks.back ( ).causes.push ( input );
		ticks.back ( ).causes.push ( request );
		ticks.back ( ).causes.push ( late );

	}

	net::causes_write ( ticks, bytes );
	report.expect ( net::causes_read ( bytes, read ) && read.count ( ) == 40, "what was written is read" );

	const net::cause& last = read [ 39 ].causes [ 0 ];

	report.expect ( read [ 39 ].tick == 80 && last.slot == 0 && last.command.tick == 83 && last.command.view_tick == 69 && last.command.view_fraction == 39000 && read [ 39 ].causes [ 1 ].kind == net::cause_kind::LENT && read [ 39 ].causes [ 1 ].bytes [ 0 ] == 39 && last.command.jumped == 2 && read [ 39 ].causes [ 2 ].kind == net::cause_kind::LATE && read [ 39 ].causes [ 2 ].command.tick == 69, "with its ticks, its views and its bytes" );

	bool refused = true;

	for ( int32_t cut = 0; cut < bytes.count ( ); cut++ ) {

		stock::list < uint8_t > part;

		part.add ( bytes.data ( ), cut );
		refused = refused && !net::causes_read ( part, read );

	}

	report.expect ( refused, "cut short anywhere it is refused" );

	for ( int32_t i = 0; i < 20000; i++ ) {

		stock::list < uint8_t > bad = bytes;

		for ( int32_t n = 0; n < 3; n++ )
			bad [ static_cast < int32_t > ( stock::random_below ( random, bad.count ( ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		if ( !net::causes_read ( bad, read ) )
			continue;

		for ( int32_t t = 1; t < read.count ( ); t++ )
			if ( read [ t ].tick != read [ t - 1 ].tick + 1 )
				return ( void ) report.expect ( false, "damaged ticks stay in order" );

	}

}

void tests::repeating_tests ( suite& into ) {

	into.add ( "a_recorded_match_can_be_run_again", a_recorded_match_can_be_run_again );
	into.add ( "a_match_run_again_tells_where_it_differs", a_match_run_again_tells_where_it_differs );
	into.add ( "damaged_causes_are_refused", damaged_causes_are_refused );

}