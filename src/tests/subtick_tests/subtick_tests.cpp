#include "tests/subtick_tests/subtick_tests.h"
#include "input/maps/maps.h"
#include "net/prediction/inputs/inputs.h"
#include "net/prediction/rewinding/rewinding.h"
#include "play/session/session.h"
#include "play/bodies/bodies.h"
#include "world/replays/replays.h"
#include "world/resources/resources.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

bool tests::subtick_bench::open ( check& report ) {

	stock::text why;

	return report.expect ( input::maps_read ( SUBTICK_ACTIONS, stock::length ( SUBTICK_ACTIONS ), map, why ), why.get ( ) );

}

void tests::subtick_bench::key ( const char* name, bool down, int64_t at ) {

	input::device_change one;

	one.kind = input::change_kind::KEY;
	one.code = static_cast < int32_t > ( input::devices_key_named ( name ) );
	one.down = down;
	one.time = SUBTICK_START + at;
	input::stamps_add ( frame.changes, one );
	input::devices_apply ( frame, one, true );

}

void tests::subtick_bench::motion ( float dx, float dy, int64_t at ) {

	input::device_change one;

	one.kind = input::change_kind::MOTION;
	one.dx = dx;
	one.dy = dy;
	one.time = SUBTICK_START + at;
	input::stamps_add ( frame.changes, one );

}

lathe::input tests::subtick_bench::tick ( int64_t length ) {

	lathe::input out;
	input::device_state ended;

	input::stamps_window ( frame.changes, now, length );
	input::moments_state ( frame, now + length, ended );
	input::actions_sample ( map, player, ended, now + length );
	input::actions_fill ( map, player, out );
	input::moments_fill ( map, player, frame, rules, static_cast < double > ( length ) / 1.0e9, out );
	now += length;
	input::stamps_prune ( frame.changes, now );

	return out;

}

bool tests::subtick_near ( float value, double wanted, double off ) {

	return stock::abs ( static_cast < double > ( value ) - wanted ) <= off;

}

void tests::subtick_events_land_in_their_ticks ( check& report ) {

	subtick_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.key ( "J", true, SUBTICK_LENGTH / 4 );
	bench.key ( "J", false, SUBTICK_LENGTH + SUBTICK_LENGTH * 3 / 5 );
	bench.key ( "P", true, SUBTICK_LENGTH * 2 + SUBTICK_LENGTH / 2 );
	bench.key ( "Space", true, SUBTICK_LENGTH * 2 + SUBTICK_LENGTH * 9 / 10 );

	lathe::input ticks [ 3 ];

	for ( lathe::input& one : ticks )
		one = bench.tick ( SUBTICK_LENGTH );

	report.expect ( ticks [ 0 ].event_count == 1 && ticks [ 0 ].events [ 0 ].action == 0 && ticks [ 0 ].events [ 0 ].down == 1 && ticks [ 0 ].events [ 0 ].fraction == 0.25f, "a press a quarter into the first tick lands there at 0.25, even when the ticks run in one batch" );
	report.expect ( ticks [ 0 ].start_buttons == 0 && ticks [ 0 ].buttons == 1 && ticks [ 0 ].pressed == 1, "the button is up at the tick's start and down at its end" );
	report.expect ( ticks [ 1 ].event_count == 1 && ticks [ 1 ].events [ 0 ].down == 0 && subtick_near ( ticks [ 1 ].events [ 0 ].fraction, 0.6, 2.0e-5 ) && ticks [ 1 ].start_buttons == 1 && ticks [ 1 ].buttons == 0, "the release is in the second tick at 0.6" );
	report.expect ( ticks [ 2 ].event_count == 1 && ticks [ 2 ].events [ 0 ].action == 1 && subtick_near ( ticks [ 2 ].events [ 0 ].fraction, 0.9, 2.0e-5 ), "the jump in the third at 0.9, and a key bound to nothing makes no event" );
	report.same ( bench.frame.changes.count, 0, "and nothing is left over" );

	bench.key ( "J", true, 0 );

	lathe::input late = bench.tick ( SUBTICK_LENGTH );

	report.expect ( late.event_count == 1 && late.events [ 0 ].fraction == 0.0f, "a change that comes in after its tick ran lands at the start of the next one" );

}

void tests::walking_covers_the_same_ground_at_every_tick_rate ( check& report ) {

	const int64_t lengths [ 4 ] = { 31250000ll, 15625000ll, 7812500ll, 3333333ll };
	const char* names [ 4 ] = { "32", "64", "128", "300" };

	for ( int32_t r = 0; r < 4; r++ ) {

		subtick_bench bench;

		if ( !bench.open ( report ) )
			return;

		bench.key ( "W", true, 10300000ll );
		bench.key ( "J", true, 33300000ll );
		bench.key ( "J", false, 34100000ll );
		bench.key ( "W", false, 57900000ll );
		bench.key ( "D", true, 60100000ll );
		bench.key ( "D", false, 81700000ll );

		double x = 0.0;
		double y = 0.0;
		double fired_at = 0.0;

		while ( bench.now < SUBTICK_START + 90000000ll ) {

			lathe::input given = bench.tick ( lengths [ r ] );

			for ( lathe::stretch one : lathe::stretches ( given, static_cast < double > ( lengths [ r ] ) / 1.0e9 ) ) {

				fired_at = ( one.pressed & 1u ) != 0 ? y : fired_at;
				x += static_cast < double > ( one.move.x * one.seconds );
				y += static_cast < double > ( one.move.y * one.seconds );

			}

		}

		report.expect ( stock::abs ( y + 0.0476 ) < 2.0e-6 && stock::abs ( x - 0.0216 ) < 2.0e-6, stock::text ( stock::writer ( ).add ( "at " ).add ( names [ r ] ).add ( " ticks a second, 47.6 ms forward and 21.6 ms right at 1 m/s move " ).fixed ( -y * 1000.0, 3 ).add ( " and " ).fixed ( x * 1000.0, 3 ).add ( " mm" ).get ( ) ).get ( ) );
		report.expect ( stock::abs ( fired_at + 0.023 ) < 2.0e-6, "and the shot 23 ms into the run leaves from 23 mm along it" );

	}

}

void tests::holds_and_taps_act_at_their_moment_at_every_tick_rate ( check& report ) {

	const int64_t lengths [ 4 ] = { 50000000ll, 15625000ll, 7812500ll, 1000000ll };
	const char* letters = "lathe actions 1\naction charge button 0 hold 200\naction dodge button 1 tap 120\nbind charge key \"J\"\nbind dodge key \"K\"\n";

	for ( int64_t length : lengths ) {

		subtick_bench bench;
		stock::text why;

		if ( !report.expect ( input::maps_read ( letters, stock::length ( letters ), bench.map, why ), why.get ( ) ) )
			return;

		bench.key ( "J", true, 10300000ll );
		bench.key ( "K", true, 30000000ll );
		bench.key ( "K", false, 90500000ll );
		bench.key ( "J", false, 260700000ll );
		bench.key ( "K", true, 300000000ll );
		bench.key ( "J", true, 305000000ll );
		bench.key ( "K", false, 450000000ll );
		bench.key ( "J", false, 504900000ll );
		bench.key ( "K", true, 510000000ll );
		bench.key ( "K", false, 520000000ll );
		bench.key ( "K", true, 530000000ll );
		bench.key ( "K", false, 540000000ll );

		const double wanted [ 5 ] = { 90.5, 210.3, 260.7, 520.0, 540.0 };
		const uint32_t actions [ 5 ] = { 1, 0, 0, 1, 1 };
		int32_t seen = 0;
		int32_t ended = 0;
		bool right = true;

		while ( bench.now < SUBTICK_START + 600000000ll ) {

			double from = static_cast < double > ( bench.now - SUBTICK_START ) / 1.0e6;
			lathe::input given = bench.tick ( length );

			for ( uint32_t e = 0; e < given.event_count; e++ ) {

				const lathe::input_event& one = given.events [ e ];

				if ( one.action == 1 && one.down == 0 ) {

					ended++;

					continue;

				}

				right = right && seen < 5 && one.action == actions [ seen ] && one.down == ( seen == 2 ? 0u : 1u ) && stock::abs ( from + static_cast < double > ( one.fraction ) * static_cast < double > ( length ) / 1.0e6 - wanted [ seen ] ) < 0.001;
				seen++;

			}

		}

		report.expect ( right && seen == 5, stock::writer ( ).add ( "in ticks of " ).fixed ( static_cast < double > ( length ) / 1.0e6, 3 ).add ( " ms, a hold of 200 ms presses 200 ms after the key, a tap at its release, and too short a hold or too long a tap not at all" ).get ( ) );
		report.same ( ended, 3, "and each of the three taps ends once" );

	}

}

void tests::a_pressed_way_turns_on_and_off_at_its_moment ( check& report ) {

	const int64_t lengths [ 4 ] = { 50000000ll, 15625000ll, 7812500ll, 1000000ll };
	const int64_t turns [ 10 ] = { 10300000ll, 40000000ll, 100700000ll, 120000000ll, 200200000ll, 220000000ll, 402000000ll, 404000000ll, 406000000ll, 408000000ll };
	const double wanted [ 6 ] = { 10.3, 100.7, 200.2, 300.0, 402.0, 406.0 };
	const char* letters = "lathe actions 1\naction crouch button 0 way press\nbind crouch key \"C\"\n";

	for ( int64_t length : lengths ) {

		subtick_bench bench;
		stock::text why;
		double late = static_cast < double > ( length ) / 1.0e6;
		int32_t seen = 0;
		bool held = false;
		bool right = true;
		bool steady = true;
		bool fine = input::maps_read ( letters, stock::length ( letters ), bench.map, why );

		if ( !report.expect ( fine, why.get ( ) ) )
			return;

		for ( int32_t i = 0; i < 10; i++ )
			bench.key ( "C", i % 2 == 0, turns [ i ] );

		input::actions_start ( bench.map, bench.player );

		while ( bench.now < SUBTICK_START + 500000000ll ) {

			int64_t since = bench.now - SUBTICK_START;
			double from = static_cast < double > ( since ) / 1.0e6;

			input::actions_context ( bench.map, bench.player, "game", since < 300000000ll || since >= 350000000ll );

			lathe::input given = bench.tick ( length );

			steady = steady && ( given.start_buttons & 1u ) == ( held ? 1u : 0u );

			for ( uint32_t e = 0; e < given.event_count; e++ ) {

				double at = from + static_cast < double > ( given.events [ e ].fraction ) * late;

				held = given.events [ e ].down != 0;
				right = right && seen < 6 && held == ( seen % 2 == 0 ) && at > wanted [ seen ] - 0.001 && at < wanted [ seen ] + ( seen == 3 ? late : 0.001 );
				seen++;

			}

			steady = steady && ( given.buttons & 1u ) == ( held ? 1u : 0u );

		}

		report.expect ( right && seen == 6, stock::writer ( ).add ( "in ticks of " ).fixed ( late, 3 ).add ( " ms one press turns it on and the next off, twice within a tick too, and its context lets go of it when it ends; changes seen " ).number ( seen ).get ( ) );
		report.expect ( steady, "and the button is held between them in every tick" );

	}

}

void tests::a_press_during_a_flick_keeps_the_exact_aim ( check& report ) {

	const int64_t lengths [ 2 ] = { SUBTICK_LENGTH * 2, SUBTICK_LENGTH };

	for ( int64_t length : lengths ) {

		subtick_bench bench;

		if ( !bench.open ( report ) )
			return;

		for ( int64_t i = 1; i <= 15; i++ )
			bench.motion ( 8.0f, -2.0f, i * 1000000ll );

		bench.key ( "J", true, 5500000ll );

		lathe::input given = bench.tick ( length );
		const lathe::input_event* press = nullptr;

		for ( uint32_t e = 0; e < given.event_count; e++ )
			if ( given.events [ e ].action == 0 )
				press = &given.events [ e ];

		report.expect ( press && subtick_near ( press->aim.x, 0.040, 1.0e-6 ) && subtick_near ( press->aim.y, 0.010, 1.0e-6 ), "a press after 5 of 15 mouse reports carries those 5 reports of turning and no more" );
		report.expect ( subtick_near ( given.aim.x, 0.120, 1.0e-6 ) && subtick_near ( given.aim.y, 0.030, 1.0e-6 ), "and the tick ends with all 15" );

		lathe::input next = bench.tick ( length );

		report.expect ( next.start_aim.x == given.aim.x && next.start_aim.y == given.aim.y, "where the next one starts" );

	}

}

void tests::tilting_a_pad_turns_the_aim_at_its_moment ( check& report ) {

	const int64_t lengths [ 3 ] = { 100000000ll, 50000000ll, 5000000ll };

	for ( int64_t length : lengths ) {

		subtick_bench bench;
		stock::text why;
		const lathe::input_event* press = nullptr;
		lathe::input given;
		lathe::vector2 pressed;

		if ( !report.expect ( input::maps_read ( SUBTICK_GYRO, stock::length ( SUBTICK_GYRO ), bench.map, why ), why.get ( ) ) )
			return;

		for ( int32_t seat = 0; seat < 2; seat++ ) {

			for ( int64_t i = 0; i <= 25; i++ ) {

				os::pad_report one;

				one.seat = seat;
				one.connected = true;
				one.state.gyro [ 0 ] = 0.25f;
				one.state.gyro [ 1 ] = seat == 1 ? -1.0f : 9.0f;
				os::pad_press ( one.state, os::pad_button::LEFT_TRIGGER, i >= 5 );
				os::pad_press ( one.state, os::pad_button::RIGHT_TRIGGER, seat == 1 && i >= 15 );
				input::devices_pad_reported ( one, SUBTICK_START + i * 4000000ll, bench.frame );

			}

		}

		while ( bench.now < SUBTICK_START + 100000000ll ) {

			given = bench.tick ( length );
			press = nullptr;

			for ( uint32_t e = 0; e < given.event_count; e++ )
				if ( given.events [ e ].action == 0 )
					press = &given.events [ e ];

			pressed = press ? press->aim : pressed;

		}

		report.expect ( subtick_near ( given.aim.x, 0.152, 1.0e-5 ) && subtick_near ( given.aim.y, 0.038, 1.0e-5 ), "a pad turned right at 1 radian a second and up at a quarter turns the aim twice as far for the 76 ms its trigger is down, and pad 0 does nothing" );
		report.expect ( subtick_near ( pressed.x, 0.08, 1.0e-5 ) && subtick_near ( pressed.y, 0.02, 1.0e-5 ), "a shot 40 ms into it carries the aim of that moment" );

	}

}

void tests::changes_past_the_limit_are_counted ( check& report ) {

	subtick_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.rules.most = 4;

	for ( int64_t i = 0; i < 5; i++ ) {

		bench.key ( "J", true, ( i * 2 + 1 ) * 1000000ll );
		bench.key ( "J", false, ( i * 2 + 2 ) * 1000000ll );

	}

	lathe::input given = bench.tick ( SUBTICK_LENGTH );

	report.expect ( given.event_count == 4 && given.lost == 6, "with room for 4 changes, 10 leave 4 and report 6 lost" );
	report.expect ( given.events [ 0 ].down == 1 && given.events [ 1 ].down == 0 && given.events [ 2 ].down == 1 && given.events [ 3 ].down == 0 && given.buttons == 0, "in whole presses, so the button still ends up" );
	report.same ( static_cast < int32_t > ( bench.tick ( SUBTICK_LENGTH ).lost ), 0, "and the next tick starts counting again" );

}

void tests::whole_actions_and_sub_tick_off_start_with_the_tick ( check& report ) {

	subtick_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.key ( "J", true, SUBTICK_LENGTH / 4 );
	bench.key ( "E", true, SUBTICK_LENGTH / 2 );
	bench.key ( "E", false, SUBTICK_LENGTH * 3 / 4 );

	lathe::input given = bench.tick ( SUBTICK_LENGTH );

	report.expect ( given.event_count == 3 && given.events [ 0 ].action == 2 && given.events [ 0 ].down == 1 && given.events [ 0 ].fraction == 0.0f && given.events [ 1 ].action == 2 && given.events [ 1 ].down == 0 && given.events [ 1 ].fraction == 0.0f, "an action marked whole happens at the tick's start, a press and release inside one tick included" );
	report.expect ( given.events [ 2 ].action == 0 && given.events [ 2 ].fraction == 0.25f && given.pressed == 5 && given.buttons == 1, "while the others keep their moment" );

	bench.rules.on = false;
	bench.key ( "J", false, SUBTICK_LENGTH + SUBTICK_LENGTH / 3 );
	bench.key ( "W", true, SUBTICK_LENGTH + SUBTICK_LENGTH / 2 );
	given = bench.tick ( SUBTICK_LENGTH );
	report.expect ( given.event_count == 1 && given.events [ 0 ].action == 0 && given.events [ 0 ].fraction == 0.0f && given.start_move.y == -1.0f && given.move.y == -1.0f, "with sub-tick off every change counts for the whole tick" );

}

void tests::input_commands_refuse_forged_moments ( check& report ) {

	const auto refused = [ ] ( const lathe::input& given ) {

		stock::pack_writer out;
		lathe::input back;

		net::inputs_pack ( out, given, nullptr );
		out.finish ( );

		stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );

		return !net::inputs_unpack ( in, nullptr, back );

	};

	lathe::input honest;

	honest.event_count = 2;
	honest.events [ 0 ].fraction = 0.25f;
	honest.events [ 0 ].down = 1;
	honest.events [ 1 ].fraction = 0.75f;
	report.expect ( !refused ( honest ), "changes in order are taken" );

	lathe::input forged = honest;

	forged.events [ 1 ].fraction = 0.125f;
	report.expect ( refused ( forged ), "a change that claims to come before the one ahead of it refuses the command" );
	forged = honest;
	forged.events [ 1 ].action = 40;
	report.expect ( refused ( forged ), "so does an action that does not exist" );
	forged = honest;
	forged.events [ 1 ].action = LATHE_INPUT_NO_ACTION;
	forged.events [ 1 ].down = 1;
	report.expect ( refused ( forged ), "and a press of no action" );

	stock::pack_writer many;
	lathe::input back;

	many.flag ( false );
	many.varint ( 0 );
	many.flag ( false );
	many.bits ( 0, INPUTS_YAW_BITS );
	many.bits ( 0, INPUTS_PITCH_BITS );
	many.bits ( LATHE_INPUT_EVENTS + 1, INPUTS_COUNT_BITS );

	for ( int32_t i = 0; i < 200; i++ )
		many.u8 ( 0 );

	stock::pack_reader counted ( many.bytes.data ( ), many.bytes.count ( ) );

	report.expect ( !net::inputs_unpack ( counted, nullptr, back ), "and more changes than a command can hold" );

	stock::random_state chance = stock::random_seeded ( 21, 4 );
	int32_t taken = 0;
	int32_t unsound = 0;

	for ( int32_t round = 0; round < 20000; round++ ) {

		uint8_t bytes [ 64 ];

		for ( uint8_t& one : bytes )
			one = static_cast < uint8_t > ( stock::random_next ( chance ) & ( round % 2 == 0 ? 0xFFu : 0x11u ) );

		stock::pack_reader in ( bytes, 64 );

		if ( !net::inputs_unpack ( in, &honest, back ) )
			continue;

		float reached = 0.0f;
		bool sound = back.event_count <= LATHE_INPUT_EVENTS && stock::abs ( back.move.x ) <= 1.0f && stock::abs ( back.move.y ) <= 1.0f && stock::abs ( back.aim.x ) <= LATHE_PI && stock::abs ( back.aim.y ) <= LATHE_PI * 0.5f;

		for ( uint32_t e = 0; e < back.event_count && sound; e++ ) {

			sound = back.events [ e ].fraction >= reached && back.events [ e ].fraction < 1.0f && stock::abs ( back.events [ e ].move.x ) <= 1.0f && stock::abs ( back.events [ e ].aim.y ) <= LATHE_PI * 0.5f;
			reached = back.events [ e ].fraction;

		}

		taken++;
		unsound += sound ? 0 : 1;

	}

	report.expect ( taken > 100 && unsound == 0, stock::text ( stock::writer ( ).add ( "of 20,000 random commands " ).number ( taken ).add ( " are read and " ).number ( unsound ).add ( " of those hold a value out of range" ).get ( ) ).get ( ) );

}

void tests::play_ticks_fill_sub_tick_events ( check& report ) {

	world::world authored;
	play::play_state played;
	stock::list < code::module_entry > modules;
	const char* text = "lathe actions 1\naction fire button 0\nbind fire key \"J\"\n";
	stock::text why;

	played.aloud = false;
	world::world_start ( authored );

	if ( !report.expect ( play::play_start ( played, authored, modules ) && play::play_controls ( played, text, stock::length ( text ), why ), "a game starts with an action file" ) )
		return;

	input::device_frame frame;
	input::device_change one;
	int64_t start = 2000000000ll;

	one.kind = input::change_kind::KEY;
	one.code = static_cast < int32_t > ( input::devices_key_named ( "J" ) );
	one.down = true;
	one.time = start + SUBTICK_LENGTH * 37 / 100;
	input::stamps_add ( frame.changes, one );
	frame.keys [ one.code ] = true;
	input::stamps_window ( frame.changes, start, SUBTICK_LENGTH );
	play::play_tick ( played, &frame );

	lathe::input seen;

	stock::bytes_copy ( &seen, world::resource_read ( *played.in, played.in->types.input ), sizeof ( lathe::input ) );
	report.expect ( seen.event_count == 1 && subtick_near ( seen.events [ 0 ].fraction, 0.37, 2.0e-5 ) && ( seen.buttons & 1u ) != 0, "the tick's input holds the press at 0.37 of the tick" );
	report.expect ( !played.past.inputs.empty ( ) && played.past.inputs.back ( ).event_count == 1, "and the rewind history keeps it" );

}

void tests::replays_keep_sub_tick_events ( check& report ) {

	world::world start;
	world::schedule plan;
	world::world_replay tape;
	lathe::input given;

	world::world_start ( start );
	world::resource_add ( start, start.types.input );
	report.expect ( world::replay_begin ( tape, start, start.types.input ), "a replay begins" );
	given.event_count = 1;
	given.events [ 0 ].action = 3;
	given.events [ 0 ].down = 1;
	given.events [ 0 ].fraction = 0.37f;
	given.events [ 0 ].aim = { 1.5f, -1.25f };

	for ( int32_t t = 0; t < 4; t++ )
		world::replay_tick ( tape, start, plan, nullptr, &given );

	stock::list < uint8_t > bytes;
	world::world_replay loaded;

	world::replay_save ( tape, bytes );
	report.expect ( world::replay_load ( bytes.data ( ), bytes.count ( ), loaded ) && loaded.input_size == static_cast < int32_t > ( sizeof ( lathe::input ) ), "the tape stores the whole input, events included" );

	lathe::input back;

	if ( loaded.inputs.count ( ) >= static_cast < int32_t > ( sizeof ( lathe::input ) ) )
		stock::bytes_copy ( &back, loaded.inputs.data ( ), sizeof ( lathe::input ) );

	report.expect ( back.event_count == 1 && back.events [ 0 ].fraction == 0.37f && back.events [ 0 ].aim.y == -1.25f, "and reads them back exactly" );

	world::world again;

	world::world_start ( again );
	report.expect ( world::replay_play ( loaded, again, plan, nullptr ).fine, "so the replay plays back to the same bits" );

}

void tests::input_commands_carry_sub_tick_events ( check& report ) {

	subtick_bench bench;
	net::input_ring ring;
	stock::pack_writer out;

	if ( !bench.open ( report ) )
		return;

	bench.key ( "W", true, SUBTICK_LENGTH / 5 );
	bench.motion ( 100.0f, -40.0f, SUBTICK_LENGTH / 4 );
	bench.key ( "J", true, SUBTICK_LENGTH * 37 / 100 );
	bench.key ( "J", false, SUBTICK_LENGTH * 9 / 10 );
	bench.key ( "D", true, SUBTICK_LENGTH + SUBTICK_LENGTH / 2 );
	net::inputs_start ( ring );

	for ( int64_t t = 50; t < 52; t++ ) {

		net::input_command one;

		one.tick = t;
		one.view_tick = t;
		one.given = bench.tick ( SUBTICK_LENGTH );
		net::inputs_settle ( one.given );
		net::inputs_put ( ring, one );

	}

	net::inputs_write ( out, 1, 0, ring, 51, 2 );

	stock::pack_reader in ( out.bytes.data ( ), out.bytes.count ( ) );
	net::input_message read;

	if ( !report.expect ( net::inputs_read ( in, read ) && read.commands.count ( ) == 2, "two commands with their changes read back" ) )
		return;

	const lathe::input& first = read.commands [ 0 ].given;

	report.expect ( stock::bytes_equal ( &first, &net::inputs_at ( ring, 50 )->given, sizeof ( lathe::input ) ) && stock::bytes_equal ( &read.commands [ 1 ].given, &net::inputs_at ( ring, 51 )->given, sizeof ( lathe::input ) ), "the server reads exactly the bits the client played" );
	report.expect ( first.events [ 0 ].action == LATHE_INPUT_NO_ACTION && first.events [ 0 ].move.y == -1.0f && subtick_near ( first.aim.x, 0.1, 2.0e-6 ) && subtick_near ( first.aim.y, 0.04, 2.0e-6 ), "with the start of a walk, and the aim to three millionths of a radian" );
	report.expect ( out.bytes.count ( ) < 100, stock::text ( stock::writer ( ).add ( "two ticks with five changes and the turning between them take " ).number ( out.bytes.count ( ) ).add ( " bytes" ).get ( ) ).get ( ) );

}

void tests::lag_compensation_rewinds_to_the_fraction ( check& report ) {

	world::world in;
	net::rewind_history history;

	world::world_start ( in );

	const int32_t made_types [ 4 ] = { in.types.position, in.types.rotation, in.types.collider_3d, in.types.net_entity };
	world::entity target = world::world_create_with ( in, made_types, 4 );
	world::entity shooter = world::world_create ( in );
	const float size [ 3 ] = { 1.0f, 2.0f, 1.0f };
	const float center [ 3 ] = { 0.0f, 1.0f, 0.0f };
	uint8_t* box = world::world_write ( in, target, in.types.collider_3d );

	stock::bytes_copy ( box + 4, size, 12 );
	stock::bytes_copy ( box + 24, center, 12 );
	net::rewind_start ( history, 32, 1 );

	const double places [ 3 ] = { 0.0, 4.0, 8.0 };

	for ( int32_t t = 0; t < 3; t++ ) {

		const double place [ 3 ] = { places [ t ], 0.0, 0.0 };

		stock::bytes_copy ( world::world_write ( in, target, in.types.position ), place, 24 );
		net::rewind_record ( history, in, 10 + t );

	}

	const float from [ 3 ] = { 1.48f, 1.0f, -10.0f };
	const float toward [ 3 ] = { 0.0f, 0.0f, 1.0f };
	lathe::hit found;

	report.expect ( net::rewind_cast ( history, in, 10.37, shooter, from, toward, 30.0f, 0xFFFFFFFFu, found ), "a shot at 0.37 of tick 10 hits the target where it was at that moment, 1.48 m along" );
	report.expect ( !net::rewind_cast ( history, in, 10.0, shooter, from, toward, 30.0f, 0xFFFFFFFFu, found ), "the same shot at the tick's start misses it" );
	report.expect ( !play::bodies_ray ( in, false, from, toward, 30.0f, 0xFFFFFFFFu, shooter, found ), "and so does one at the present" );

	lathe::probe line;
	lathe::passage crossed;

	line.kind = lathe::PROBE_THROUGH;
	line.from = { 1.98f, 1.0f, -10.0f };
	line.direction = { 0.0f, 0.0f, 1.0f };
	line.distance = 30.0f;
	report.expect ( net::rewind_probe ( history, in, 10.37, shooter, line, nullptr, &crossed, 1, nullptr ) == 1 && stock::abs ( crossed.from - 9.5f ) < 1.0e-3f && stock::abs ( crossed.thickness ( ) - 1.0f ) < 1.0e-3f, "a line through the target at that moment gives its thickness there" );

	double now [ 3 ] = { };

	stock::bytes_copy ( now, world::world_read ( in, target, in.types.position ), 24 );
	report.expect ( now [ 0 ] == 8.0, "the target is back where it is after the cast" );

	const float middle [ 3 ] = { 6.0f, 1.0f, -10.0f };

	history.every = 2;
	report.expect ( net::rewind_cast ( history, in, 11.5, shooter, middle, toward, 30.0f, 0xFFFFFFFFu, found ), "with a snapshot every second tick, a client at tick 11.5 shows it three quarters of the way from tick 10 to tick 12, 6 m along" );
	stock::bytes_copy ( &history.frames [ 11 ].poses [ 0 ].place, &places [ 0 ], 8 );
	report.expect ( net::rewind_cast ( history, in, 11.5, shooter, middle, toward, 30.0f, 0xFFFFFFFFu, found ), "whatever it did in tick 11, which the client never saw" );

}

void tests::subtick_tests ( suite& into ) {

	into.add ( "subtick_events_land_in_their_ticks", subtick_events_land_in_their_ticks );
	into.add ( "walking_covers_the_same_ground_at_every_tick_rate", walking_covers_the_same_ground_at_every_tick_rate );
	into.add ( "holds_and_taps_act_at_their_moment_at_every_tick_rate", holds_and_taps_act_at_their_moment_at_every_tick_rate );
	into.add ( "a_pressed_way_turns_on_and_off_at_its_moment", a_pressed_way_turns_on_and_off_at_its_moment );
	into.add ( "a_press_during_a_flick_keeps_the_exact_aim", a_press_during_a_flick_keeps_the_exact_aim );
	into.add ( "tilting_a_pad_turns_the_aim_at_its_moment", tilting_a_pad_turns_the_aim_at_its_moment );
	into.add ( "changes_past_the_limit_are_counted", changes_past_the_limit_are_counted );
	into.add ( "whole_actions_and_sub_tick_off_start_with_the_tick", whole_actions_and_sub_tick_off_start_with_the_tick );
	into.add ( "play_ticks_fill_sub_tick_events", play_ticks_fill_sub_tick_events );
	into.add ( "replays_keep_sub_tick_events", replays_keep_sub_tick_events );
	into.add ( "input_commands_carry_sub_tick_events", input_commands_carry_sub_tick_events );
	into.add ( "input_commands_refuse_forged_moments", input_commands_refuse_forged_moments );
	into.add ( "lag_compensation_rewinds_to_the_fraction", lag_compensation_rewinds_to_the_fraction );

}