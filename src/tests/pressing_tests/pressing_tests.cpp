#include "tests/pressing_tests/pressing_tests.h"
#include "tests/subtick_tests/subtick_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "input/maps/maps.h"
#include "world/events/events.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::pressing_hear ( world::system_context& context ) {

	int32_t count = 0;

	world::events_read ( *context.in, context.in->types.net_odd, count );
	*static_cast < int32_t* > ( context.record->given ) += count;

}

int32_t tests::pressing_found ( const stock::list < net::odd_timing >& found, uint32_t kind, uint32_t action ) {

	int32_t count = 0;

	for ( const net::odd_timing& one : found )
		count += one.kind == kind && one.action == action ? 1 : 0;

	return count;

}

void tests::a_press_sooner_than_its_wait_is_left_out_at_every_tick_rate ( check& report ) {

	const int64_t ms = 1000000ll;
	const int64_t lengths [ 4 ] = { 31250000ll, 15625000ll, 7812500ll, 3333333ll };
	const char* text = "lathe actions 1\naction fire button 0 alone wait 100\naction jump button 1\nbind fire key \"J\"\nbind jump key \"Space\"\n";

	for ( int64_t length : lengths ) {

		subtick_bench bench;
		stock::lines_writer written;
		stock::text why;

		if ( !report.expect ( input::maps_read ( text, stock::length ( text ), bench.map, why ), why.get ( ) ) )
			return;

		input::maps_write ( bench.map, written );
		report.expect ( bench.map.actions [ 0 ].wait == 100 && bench.map.actions [ 0 ].alone && stock::text ( written.out.get ( ) ).find ( "action fire button 0 alone wait 100" ) >= 0, "the action file keeps the wait" );
		bench.key ( "J", true, 50 * ms );
		bench.key ( "J", false, 70 * ms );
		bench.key ( "J", true, 120 * ms );
		bench.key ( "Space", true, 125 * ms );
		bench.key ( "J", false, 180 * ms );
		bench.key ( "J", true, 190 * ms );

		int32_t fired = 0;
		int32_t jumped = 0;
		bool held = false;
		double last = 0.0;

		for ( int64_t at = 0; at < 250 * ms; at += length ) {

			lathe::input given = bench.tick ( length );

			for ( uint32_t e = 0; e < given.event_count; e++ ) {

				if ( given.events [ e ].action == 0 && given.events [ e ].down != 0 ) {

					fired++;
					last = static_cast < double > ( at ) / 1.0e6 + static_cast < double > ( given.events [ e ].fraction ) * static_cast < double > ( length ) / 1.0e6;

				}

			}

			jumped += ( given.pressed & 2u ) != 0 ? 1 : 0;
			held = held || ( at > 71 * ms && at + length < 189 * ms && ( given.buttons & 1u ) != 0 );

		}

		report.expect ( fired == 2 && last > 189.9 && last < 190.1 && !held && jumped == 1, stock::writer ( ).add ( "of presses at 50, 120 and 190 ms the one 70 ms after the first is left out and never held, at ticks of " ).fixed ( static_cast < double > ( length ) / 1.0e6, 2 ).add ( " ms" ).get ( ) );

	}

}

void tests::one_key_cannot_press_two_actions_marked_alone ( check& report ) {

	subtick_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.key ( "J", true, SUBTICK_LENGTH / 2 );
	bench.key ( "Space", true, SUBTICK_LENGTH / 2 );
	report.expect ( bench.tick ( SUBTICK_LENGTH ).pressed == 3u, "two actions pressed in the same instant both count" );
	bench.key ( "J", false, SUBTICK_LENGTH * 3 / 2 );
	bench.key ( "Space", false, SUBTICK_LENGTH * 3 / 2 );
	bench.tick ( SUBTICK_LENGTH );

	for ( input::action& one : bench.map.actions )
		one.alone = true;

	bench.key ( "J", true, SUBTICK_LENGTH * 5 / 2 );
	bench.key ( "Space", true, SUBTICK_LENGTH * 5 / 2 );

	lathe::input both = bench.tick ( SUBTICK_LENGTH );

	report.expect ( both.pressed == 0 && both.buttons == 0 && both.event_count == 0, "and neither when both are marked alone" );
	report.expect ( bench.tick ( SUBTICK_LENGTH ).start_buttons == 0, "nor are they held in the ticks after" );
	bench.key ( "J", false, SUBTICK_LENGTH * 9 / 2 );
	bench.key ( "Space", false, SUBTICK_LENGTH * 9 / 2 );
	bench.tick ( SUBTICK_LENGTH );
	bench.key ( "J", true, SUBTICK_LENGTH * 11 / 2 );
	bench.key ( "Space", true, SUBTICK_LENGTH * 11 / 2 + 1000000 );
	report.expect ( bench.tick ( SUBTICK_LENGTH ).pressed == 3u, "a finger a millisecond after the other presses both" );

}

void tests::a_server_leaves_out_presses_a_changed_client_sends ( check& report ) {

	prediction_bench bench;

	if ( !report.expect ( prediction_open ( bench, nullptr, 2.0 ), "a client connects" ) )
		return;

	const net::seat& seat = bench.authority.seats [ bench.player.slot ];
	world::system_record hearing;
	int32_t taken = 0;
	int32_t told = 0;

	hearing.name = stock::text ( "hear" );
	hearing.run = pressing_hear;
	hearing.given = &told;
	world::schedule_add ( bench.server_plan, hearing );
	bench.authority.settings.moments.presses.wait [ 5 ] = 1000;

	for ( int32_t t = 0; t < PREDICTION_RATE; t++ )
		prediction_step ( bench, lathe::input ( ) );

	for ( int32_t t = 0; t < 330; t++ ) {

		lathe::input given;

		if ( t % 5 < 2 && t < 320 ) {

			given.event_count = 1;
			given.events [ 0 ].action = 5;
			given.events [ 0 ].down = t % 5 == 0 ? 1 : 0;
			given.events [ 0 ].fraction = 0.25f;
			given.start_buttons = t % 5 == 0 ? 0 : 1u << 5;
			given.buttons = t % 5 == 0 ? 1u << 5 : 0;
			given.pressed = given.buttons;

		}

		prediction_step ( bench, given );
		taken += ( seat.last.given.pressed & 1u << 5 ) != 0 ? 1 : 0;

	}

	report.same ( taken, 5, "of 64 presses, one every 78.125 ms, a wait of a second leaves the first and every thirteenth after it" );
	report.same ( seat.watch.left_out, 59, "and the other 59 are counted" );
	report.expect ( pressing_found ( bench.authority.odd, lathe::ODD_PRESSES, 5 ) == 5 && pressing_found ( bench.authority.odd, lathe::ODD_HOLDS, 5 ) == 5, "and every twelve that come this evenly, and are held this evenly, are reported" );
	report.expect ( told == bench.authority.odd.count ( ) && seat.odd == told, "to the game's systems as well, and counted for the player" );
	report.expect ( bench.player.welcomed && seat.state == net::seat_state::TAKEN, "and the player stays in the game" );

}

void tests::pressing_play ( int64_t every, int64_t held, int64_t between, int64_t loose, stock::list < net::odd_timing >& found ) {

	const int64_t length = 15625000ll;
	stock::random_state dice = stock::random_seeded ( 77 );
	net::habits hands;
	stock::list < lathe::input_event > events;
	stock::list < int64_t > times;
	int64_t time = length + 1000000;

	for ( int32_t round = 0; round < PRESSING_TEST_ROUNDS; round++ ) {

		float side = round % 2 == 0 ? 1.0f : -1.0f;
		const int64_t gaps [ 3 ] = { held, every - held - between, between };
		const float sides [ 3 ] = { side, side, 0.0f };

		for ( int32_t part = 0; part < 3; part++ ) {

			lathe::input_event one;

			one.action = part == 2 ? LATHE_INPUT_NO_ACTION : 0;
			one.down = part == 0 ? 1 : 0;
			one.move.x = sides [ part ];
			events.push ( one );
			times.push ( time );
			time += gaps [ part ] + stock::random_range ( dice, static_cast < int32_t > ( -loose ), static_cast < int32_t > ( loose ) );

		}

	}

	int32_t next = 0;

	for ( int64_t start = length; next < events.count ( ); start += length ) {

		lathe::input given;

		for ( ; next < events.count ( ) && times [ next ] < start + length; next++ ) {

			events [ next ].fraction = static_cast < float > ( static_cast < double > ( times [ next ] - start ) / static_cast < double > ( length ) );
			given.events [ given.event_count++ ] = events [ next ];

		}

		net::habits_read ( hands, given, 0, start, length, found );

	}

}

void tests::timing_no_hand_keeps_is_reported ( check& report ) {

	const int64_t ms = 1000000ll;
	stock::list < net::odd_timing > script;
	stock::list < net::odd_timing > hand;
	stock::writer said;

	pressing_play ( 150 * ms, 40 * ms, 6 * ms, ms / 5, script );
	report.expect ( pressing_found ( script, lathe::ODD_PRESSES, 0 ) == 3 && pressing_found ( script, lathe::ODD_HOLDS, 0 ) == 3 && pressing_found ( script, lathe::ODD_SWAPS, 0 ) == 3, "40 rounds a script plays to within a fifth of a millisecond are reported three times each: their 39 intervals, 40 holds and 39 swaps of direction" );
	report.expect ( !script.empty ( ) && script.back ( ).spread < 2 * ms, "with how little they differed" );

	for ( const net::odd_timing& one : script ) {

		if ( one.kind != lathe::ODD_SWAPS )
			continue;

		said.clear ( );
		net::habits_say ( one, said );
		report.expect ( one.length > 5 * ms && one.length < 7 * ms && stock::text ( said.get ( ) ).find ( "12 swaps between left and right, each after " ) > 0, said.get ( ) );

	}

	pressing_play ( 150 * ms, 40 * ms, 16 * ms, 6 * ms, hand );
	report.expect ( hand.empty ( ), "the same rounds from a hand that is 6 ms early or late are not" );

}

void tests::pressing_tests ( suite& into ) {

	into.add ( "a_press_sooner_than_its_wait_is_left_out_at_every_tick_rate", a_press_sooner_than_its_wait_is_left_out_at_every_tick_rate );
	into.add ( "one_key_cannot_press_two_actions_marked_alone", one_key_cannot_press_two_actions_marked_alone );
	into.add ( "a_server_leaves_out_presses_a_changed_client_sends", a_server_leaves_out_presses_a_changed_client_sends );
	into.add ( "timing_no_hand_keeps_is_reported", timing_no_hand_keeps_is_reported );

}