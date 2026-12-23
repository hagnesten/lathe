#include "tests/gripping_tests/gripping_tests.h"
#include "tests/pad_hub_tests/pad_hub_tests.h"
#include "play/gripping/gripping.h"
#include "play/session/session.h"
#include "world/resources/resources.h"

void tests::shakes_fade_and_the_strongest_is_felt ( check& report ) {

	play::gripping_state of;
	const int64_t second = 1000000000;

	play::gripping_shake ( of, { 0.8f, 0.2f, 1.0f, -1, true }, second );
	play::gripping_shake ( of, { 0.5f, 0.0f, 2.0f, 1, false }, second );

	play::pad_shaken first = play::gripping_level ( of, 0, second + second / 4 );
	play::pad_shaken other = play::gripping_level ( of, 1, second + second / 2 );

	report.close ( first.low, 0.6, 1e-6, "a quarter through a second, a shake of 0.8 that fades is at 0.6" );
	report.close ( first.high, 0.15, 1e-6, "and its fast motor went from 0.2 to 0.15" );
	report.close ( other.low, 0.5, 1e-6, "pad 1 halfway feels its own steady 0.5 over the fading 0.4" );
	report.expect ( play::gripping_level ( of, 0, second * 2 ).low == 0.0f && play::gripping_level ( of, 1, second * 3 - second / 1000 ).low == 0.5f && play::gripping_level ( of, 1, second * 3 ).low == 0.0f, "each ends after its own time" );

	const lathe::pad_shake odd [ 4 ] = { { 0.5f, 0.5f, 0.0f }, { 0.5f, 0.5f, -1.0f }, { 0.5f, 0.5f, __builtin_nanf ( "" ) }, { __builtin_nanf ( "" ), 9.0f, 1.0f, 2, false } };
	play::gripping_state strange;

	for ( const lathe::pad_shake& one : odd )
		play::gripping_shake ( strange, one, 0 );

	report.expect ( strange.shakes.count ( ) == 1 && strange.shakes [ 0 ].how.low == 0.0f && strange.shakes [ 0 ].how.high == 1.0f, "a shake with no length is dropped, and a strength that is no number is none" );

	for ( int32_t i = 0; i < 100; i++ )
		play::gripping_shake ( strange, { 0.1f, 0.1f, 60.0f }, i );

	report.expect ( strange.shakes.count ( ) == GRIPPING_SHAKES_MOST && strange.shakes.back ( ).from == 99, "a game that asks every frame keeps the newest 32" );

}

void tests::a_shake_reaches_the_pad_and_stops ( check& report ) {

	play::gripping_state of;
	os::pad_reader pads;
	input::device_frame held;
	int64_t at = PAD_HUB_TEST_SECOND;

	auto frame = [ & ] ( bool quiet ) {

		play::gripping_send ( of, pads, held, quiet, at );
		os::pads_reading_poll ( pads, at );
		at += PAD_HUB_TEST_SECOND / 100;

	};

	pad_hub_fake_attach ( pads.hub );
	pad_hub_faked.connected [ 0 ] = true;
	pad_hub_faked.reports [ 0 ].packet = 1;
	frame ( false );
	report.same ( pad_hub_faked.motor_calls, 0, "a pad nobody shakes is left alone" );
	play::gripping_shake ( of, { 1.0f, 0.0f, 0.5f, -1, false }, at );

	for ( int32_t i = 0; i < 49; i++ )
		frame ( false );

	report.expect ( pad_hub_faked.motors [ 0 ].low == 65535 && pad_hub_faked.motor_calls == 2, "a steady shake of half a second is asked for once and once more on the way" );

	for ( int32_t i = 0; i < 2; i++ )
		frame ( false );

	report.expect ( pad_hub_faked.motors [ 0 ].low == 0 && of.shakes.empty ( ), "and stops at its end" );
	play::gripping_shake ( of, { 1.0f, 1.0f, 10.0f, -1, false }, at );
	frame ( false );
	report.same ( pad_hub_faked.motors [ 0 ].high, 65535, "a long one starts" );
	frame ( true );
	report.same ( pad_hub_faked.motors [ 0 ].high, 0, "is still while the game is paused or behind another window" );
	frame ( false );
	report.same ( pad_hub_faked.motors [ 0 ].high, 65535, "and comes back after" );

	for ( int32_t i = 0; i < 60; i++ ) {

		os::pads_reading_poll ( pads, at );
		at += PAD_HUB_TEST_SECOND / 100;

	}

	report.same ( pad_hub_faked.motors [ 0 ].high, 0, "a game that stops answering stops shaking within half a second" );

}

void tests::a_game_turns_contexts_off_and_reads_actions_by_name ( check& report ) {

	const char* text = "lathe actions 1\ncontext car above\naction jump button 0\naction brake button 1 context car\naction gas axis context car\naction radio button\nbind radio key \"R\"\nbind jump key \"Space\"\nbind brake key \"Space\"\nbind gas pair \"S\" \"W\"\n";
	world::world authored;
	stock::list < code::module_entry > none;
	play::play_state played;
	input::device_frame held;
	stock::text why;
	lathe::control gas;

	world::world_start ( authored );

	if ( !report.expect ( play::play_controls ( played, text, stock::length ( text ), why ) && play::play_start ( played, authored, none ), why.get ( ) ) )
		return;

	held.keys [ static_cast < int32_t > ( os::key::SPACE ) ] = true;
	held.keys [ static_cast < int32_t > ( os::key::W ) ] = true;

	auto pressed = [ & ] ( ) {

		play::play_tick ( played, &held );

		return reinterpret_cast < const lathe::input* > ( world::resource_read ( *played.in, played.in->types.input ) )->buttons;

	};

	report.same ( pressed ( ), 2, "with every context on, Space brakes and does not jump" );
	report.expect ( played.host.output.control_read ( &played, "gas", 0, gas ) && gas.x == 1.0f && !played.host.output.control_read ( &played, "wings", 0, gas ), "an action with no button is read by its name, and one that is not there is not" );
	played.host.output.control_context ( &played, "car", false );
	report.same ( pressed ( ), 1, "on foot Space jumps" );
	report.expect ( played.host.output.control_read ( &played, "gas", 0, gas ) && gas.x == 0.0f, "and the gas reads nothing" );
	played.host.output.control_context ( &played, "car", true );
	report.same ( pressed ( ), 2, "back in the car it brakes again" );

	lathe::control radio;

	auto read = [ & ] ( ) {

		played.host.output.control_read ( &played, "radio", 0, radio );
		play::gripping_shown ( played );

		return radio.pressed;

	};

	auto turn = [ & ] ( bool down, int64_t at ) {

		input::device_change one;

		one.kind = input::change_kind::KEY;
		one.code = static_cast < int32_t > ( os::key::R );
		one.down = down;
		one.time = at;
		input::stamps_add ( held.changes, one );
		input::devices_apply ( held, one, true );

	};

	input::stamps_window ( held.changes, 0, 10000000 );
	turn ( true, 4000000 );
	turn ( false, 6000000 );
	pressed ( );
	report.expect ( read ( ) && !radio.held, "a press of 2 ms between two pictures is seen in the next one, though the key is up again" );
	report.expect ( !read ( ), "and only in that one" );
	input::stamps_prune ( held.changes, 10000000 );
	input::stamps_window ( held.changes, 10000000, 10000000 );
	turn ( true, 14000000 );
	pressed ( );
	report.expect ( read ( ) && radio.held, "a key that stays down is pressed" );
	input::stamps_prune ( held.changes, 20000000 );
	input::stamps_window ( held.changes, 20000000, 10000000 );
	pressed ( );
	report.expect ( !read ( ) && radio.held, "and then only held" );
	play::play_stop ( played );

}

void tests::a_game_reads_keys_and_pads_raw_and_dresses_the_pad ( check& report ) {

	play::play_state played;
	os::pad_reader pads;
	input::device_frame held;
	lathe::pad_look seen;
	os::pad_state& pad = held.pads [ 1 ];

	held.keys [ static_cast < int32_t > ( os::key::W ) ] = true;
	held.mouse [ static_cast < int32_t > ( os::mouse_button::RIGHT ) ] = true;
	held.connected [ 1 ] = true;
	held.families [ 1 ] = os::pad_family::DUALSENSE;
	os::pad_press ( pad, os::pad_button::DPAD_LEFT, true );
	os::pad_move ( pad, os::pad_axis::RIGHT_TRIGGER, 0.5f );
	pad.gyro [ 1 ] = 2.0f;
	pad.touches [ 1 ] = { true, 7, 0.25f, 0.75f };
	play::gripping_light ( &played, { 0.0f, 9.0f, __builtin_nanf ( "" ) }, -1 );
	play::gripping_trigger ( &played, { false, lathe::TRIGGER_BUZZ, 0.5f, 1.0f, 0.75f, __builtin_nanf ( "" ), 1 } );
	play::gripping_send ( played.gripping, pads, held, false, 0 );
	report.expect ( play::gripping_down ( &played, "W", false ) && !play::gripping_down ( &played, "S", false ) && !play::gripping_down ( &played, "Sideways", false ), "a key is read by its name" );
	report.expect ( play::gripping_down ( &played, "right", true ) && !play::gripping_down ( &played, "left", true ) && !play::gripping_down ( &played, "top", true ), "and a mouse button" );
	report.expect ( play::gripping_pad ( &played, 1, seen ) && seen.connected && seen.make == lathe::PAD_DUALSENSE && seen.down ( lathe::PAD_LEFT ) && !seen.down ( lathe::PAD_SOUTH ) && !seen.down ( 200 ), "a pad tells what it is and which buttons are down" );
	report.expect ( seen.axes [ lathe::PAD_AXIS_RIGHT_TRIGGER ] == 0.5f && seen.turn.y == 2.0f && seen.fingers [ 1 ].down && seen.fingers [ 1 ].number == 7 && seen.fingers [ 1 ].at.y == 0.75f, "its trigger, how it turns and the finger on its touchpad" );
	report.expect ( !play::gripping_pad ( &played, 0, seen ) && !play::gripping_pad ( &played, -1, seen ) && !play::gripping_pad ( &played, DEVICES_PADS, seen ), "a seat with no pad, or no seat at all, tells nothing" );

	const os::pad_dress& first = pads.wishes [ 0 ].dress;
	const os::pad_dress& second = pads.wishes [ 1 ].dress;

	report.expect ( first.lit && first.light [ 0 ] == 0.0f && first.light [ 1 ] == 1.0f && first.light [ 2 ] == 0.0f && second.lit, "a color for every pad is kept between 0 and 1" );
	report.expect ( first.left.feel == os::trigger_feel::LOOSE && second.left.feel == os::trigger_feel::BUZZ && second.left.strength == 0.75f && second.left.rate == 1.0f && second.right.feel == os::trigger_feel::LOOSE, "and only the left trigger of pad 1 buzzes" );
	play::gripping_send ( played.gripping, pads, held, true, 0 );
	report.expect ( second.left.feel == os::trigger_feel::LOOSE && second.lit && !play::gripping_down ( &played, "W", false ) && !play::gripping_pad ( &played, 1, seen ), "while the game is paused or behind another window the trigger is loose and nothing is read" );
	play::gripping_send ( played.gripping, pads, held, false, 0 );
	report.expect ( second.left.feel == os::trigger_feel::BUZZ, "and after it buzzes again" );

}

void tests::a_wheel_pulls_until_the_game_stops_asking ( check& report ) {

	play::play_state played;
	os::pad_reader pads;
	input::device_frame held;
	int64_t at = PAD_HUB_TEST_SECOND;

	auto frame = [ & ] ( bool quiet ) {

		play::gripping_send ( played.gripping, pads, held, quiet, at );
		os::pads_reading_poll ( pads, at );
		at += PAD_HUB_TEST_SECOND / 100;

	};

	for ( int32_t i = 0; i < 2; i++ ) {

		pads.hub.seats [ i ].connected = true;
		pads.hub.seats [ i ].source = PAD_HUB_DEVICE_SOURCE + i;

	}

	pads.hub.seats [ 1 ].info.kind = os::pad_kind::WHEEL;
	pads.hub.seats [ 1 ].info.features = PAD_FEATURE_FORCE;

	const os::pad_dress& pad = pads.hub.seats [ 0 ].dress;
	const os::pad_dress& wheel = pads.hub.seats [ 1 ].dress;

	play::gripping_force ( &played, { -3.0f, 0.5f, __builtin_nanf ( "" ) } );
	frame ( false );
	report.expect ( wheel.pulls [ 0 ] == -1.0f && wheel.pulls [ 1 ] == 0.5f && wheel.pulls [ 2 ] == 0.0f, "a push stays between -1 and 1 and the others between 0 and 1" );
	report.same ( static_cast < int32_t > ( pad.pulls [ 0 ] ), 0, "a pad that has no such motor is left alone" );
	play::gripping_force ( &played, { .push = 0.25f, .pad = 0 } );
	frame ( false );
	report.expect ( wheel.pulls [ 0 ] == -1.0f, "a force for another pad changes nothing here" );
	frame ( true );
	report.expect ( wheel.pulls [ 0 ] == 0.0f && wheel.pulls [ 1 ] == 0.0f, "the wheel is free while the game is paused or behind another window" );
	frame ( false );
	report.expect ( wheel.pulls [ 0 ] == -1.0f, "and is pulled again after" );

	for ( int32_t i = 0; i < 40; i++ ) {

		os::pads_reading_poll ( pads, at );
		at += PAD_HUB_TEST_SECOND / 100;

	}

	report.expect ( wheel.pulls [ 0 ] == -1.0f, "a slow frame does not let go" );

	for ( int32_t i = 0; i < 20; i++ ) {

		os::pads_reading_poll ( pads, at );
		at += PAD_HUB_TEST_SECOND / 100;

	}

	report.expect ( wheel.pulls [ 0 ] == 0.0f && wheel.pulls [ 1 ] == 0.0f, "a game that stops answering lets go of the wheel within half a second" );

}

void tests::gripping_tests ( suite& into ) {

	into.add ( "shakes_fade_and_the_strongest_is_felt", shakes_fade_and_the_strongest_is_felt );
	into.add ( "a_shake_reaches_the_pad_and_stops", a_shake_reaches_the_pad_and_stops );
	into.add ( "a_game_reads_keys_and_pads_raw_and_dresses_the_pad", a_game_reads_keys_and_pads_raw_and_dresses_the_pad );
	into.add ( "a_wheel_pulls_until_the_game_stops_asking", a_wheel_pulls_until_the_game_stops_asking );
	into.add ( "a_game_turns_contexts_off_and_reads_actions_by_name", a_game_turns_contexts_off_and_reads_actions_by_name );

}