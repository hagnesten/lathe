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
	int64_t at = PAD_HUB_TEST_SECOND;

	auto frame = [ & ] ( bool quiet ) {

		play::gripping_send ( of, pads, quiet, at );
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

	const char* text = "lathe actions 1\ncontext car above\naction jump button 0\naction brake button 1 context car\naction gas axis context car\nbind jump key \"Space\"\nbind brake key \"Space\"\nbind gas pair \"S\" \"W\"\n";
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
	report.expect ( played.host.output.control_read ( &played, "gas", gas ) && gas.x == 1.0f && !played.host.output.control_read ( &played, "wings", gas ), "an action with no button is read by its name, and one that is not there is not" );
	played.host.output.control_context ( &played, "car", false );
	report.same ( pressed ( ), 1, "on foot Space jumps" );
	report.expect ( played.host.output.control_read ( &played, "gas", gas ) && gas.x == 0.0f, "and the gas reads nothing" );
	played.host.output.control_context ( &played, "car", true );
	report.same ( pressed ( ), 2, "back in the car it brakes again" );
	play::play_stop ( played );

}

void tests::gripping_tests ( suite& into ) {

	into.add ( "shakes_fade_and_the_strongest_is_felt", shakes_fade_and_the_strongest_is_felt );
	into.add ( "a_shake_reaches_the_pad_and_stops", a_shake_reaches_the_pad_and_stops );
	into.add ( "a_game_turns_contexts_off_and_reads_actions_by_name", a_game_turns_contexts_off_and_reads_actions_by_name );

}