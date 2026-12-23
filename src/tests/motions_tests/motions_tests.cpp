#include "tests/motions_tests/motions_tests.h"
#include "stock/math/scalar/scalar.h"

void tests::motions_bench::hold ( float x, float y, int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ ) {

		given.start_move = given.move;
		given.event_count = 0;

		if ( given.move.x != x || given.move.y != y )
			given.events [ given.event_count++ ] = { LATHE_INPUT_NO_ACTION, 0, 0.5f, { x, y }, { } };

		given.move = { x, y };
		past.note ( given, step, mirrored );

	}

}

void tests::motions_bench::press ( ) {

	given.start_move = given.move;
	given.event_count = 1;
	given.events [ 0 ] = { MOTIONS_PUNCH, 1, 0.5f, given.move, { } };
	past.note ( given, step, mirrored );

}

void tests::motions_bench::walk ( const char* ways, int32_t ticks ) {

	for ( int32_t i = 0; ways [ i ] != 0; i++ ) {

		int32_t at = ways [ i ] - '1';

		hold ( static_cast < float > ( at % 3 - 1 ), static_cast < float > ( at / 3 - 1 ), ticks );

	}

}

void tests::a_motion_then_a_button_is_a_move ( check& report ) {

	motions_bench bench;

	bench.walk ( "5236", 3 );
	bench.press ( );
	report.expect ( !bench.past.entered ( "623", MOTIONS_PUNCH ) && !bench.past.entered ( "214", MOTIONS_PUNCH ), "down, down and forward, forward is not another motion" );
	report.expect ( !bench.past.entered ( "236", MOTIONS_PUNCH + 1 ), "nor one with another button" );
	report.expect ( bench.past.entered ( "236", MOTIONS_PUNCH ), "it is the move" );
	report.expect ( !bench.past.entered ( "236", MOTIONS_PUNCH ) && !bench.past.pressed ( MOTIONS_PUNCH ), "once, and the press is used up" );

	motions_bench left;

	left.mirrored = true;
	left.walk ( "5214", 3 );
	left.press ( );
	report.expect ( left.past.entered ( "236", MOTIONS_PUNCH ), "and a player who faces left does it the other way round" );

	motions_bench dash;

	dash.walk ( "5656", 4 );
	report.expect ( dash.past.entered ( "656", LATHE_INPUT_NO_ACTION ), "two taps forward need no button" );
	dash.walk ( "6", 1 );
	report.expect ( !dash.past.entered ( "656", LATHE_INPUT_NO_ACTION ), "and are not taken twice while the second is held" );

}

void tests::a_slow_or_broken_motion_is_none ( check& report ) {

	motions_bench slow;

	slow.walk ( "523", 3 );
	slow.walk ( "6", 12 );
	slow.press ( );
	report.expect ( !slow.past.entered ( "236", MOTIONS_PUNCH ), "forward held 200 ms before the button is no longer part of the motion" );
	report.expect ( slow.past.entered ( "236", MOTIONS_PUNCH, 0.1f, 0.25f ), "unless the game allows 250" );

	motions_bench crouched;

	crouched.walk ( "2", 60 );
	crouched.walk ( "36", 3 );
	crouched.press ( );
	report.expect ( crouched.past.entered ( "236", MOTIONS_PUNCH ), "how long the first direction was held does not matter" );

	motions_bench wrong;

	wrong.walk ( "36", 3 );
	wrong.press ( );
	report.expect ( !wrong.past.entered ( "236", MOTIONS_PUNCH ) && !wrong.past.entered ( "2x6", MOTIONS_PUNCH ) && !wrong.past.entered ( "[36", MOTIONS_PUNCH ) && !wrong.past.entered ( "]", MOTIONS_PUNCH ), "a motion without its start, and words that are no motion, are never entered" );

}

void tests::a_held_direction_charges_a_move ( check& report ) {

	motions_bench bench;

	bench.walk ( "4", 20 );
	bench.walk ( "1", 20 );
	bench.walk ( "6", 2 );
	bench.press ( );
	report.expect ( bench.past.entered ( "[4]6", MOTIONS_PUNCH ), "back for 20 ticks and down and back for 20 is back for two thirds of a second" );

	motions_bench early;

	early.walk ( "54", 30 );
	early.walk ( "6", 2 );
	early.press ( );
	report.expect ( !early.past.entered ( "[4]6", MOTIONS_PUNCH ), "half a second is too short" );
	report.expect ( early.past.entered ( "[4]6", MOTIONS_PUNCH, 0.1f, 0.15f, 0.4f ), "for a move that wants 600 ms, not for one that wants 400" );

}

void tests::a_press_is_kept_until_it_can_be_used ( check& report ) {

	motions_bench bench;

	bench.press ( );
	bench.hold ( 0.0f, 0.0f, 5 );
	report.expect ( !bench.past.pressed ( MOTIONS_PUNCH, 0.08f ), "a press of 92 ms ago is too old for 80" );
	report.expect ( bench.past.pressed ( MOTIONS_PUNCH ) && !bench.past.pressed ( MOTIONS_PUNCH ), "and is taken once by the first move that can use it within 100" );

	motions_bench fast;

	fast.step = 1.0 / 128.0;
	fast.press ( );
	fast.hold ( 0.0f, 0.0f, 10 );
	report.expect ( !fast.past.pressed ( MOTIONS_PUNCH, 0.08f ) && fast.past.pressed ( MOTIONS_PUNCH, 0.085f ), "at 128 ticks a second the same time is more ticks" );

}

void tests::a_motion_inside_one_tick_counts ( check& report ) {

	motions_bench bench;

	bench.step = 1.0 / 20.0;
	bench.hold ( 0.0f, 0.0f, 2 );
	bench.given.events [ 0 ] = { LATHE_INPUT_NO_ACTION, 0, 0.1f, { 0.0f, -1.0f }, { } };
	bench.given.events [ 1 ] = { LATHE_INPUT_NO_ACTION, 0, 0.3f, { 0.7f, -0.7f }, { } };
	bench.given.events [ 2 ] = { LATHE_INPUT_NO_ACTION, 0, 0.6f, { 1.0f, 0.0f }, { } };
	bench.given.events [ 3 ] = { MOTIONS_PUNCH, 1, 0.8f, { 1.0f, 0.0f }, { } };
	bench.given.event_count = 4;
	bench.given.move = { 1.0f, 0.0f };
	bench.past.note ( bench.given, bench.step );
	report.expect ( bench.past.entered ( "236", MOTIONS_PUNCH ), "a whole motion between two ticks of a slow server is still the move" );
	report.close ( bench.past.marks [ 0 ].ago, 0.01, 0.0001, "and its press is dated to its moment, a fifth of a tick before the end" );

}

void tests::a_long_match_of_presses_keeps_a_charge ( check& report ) {

	motions_bench bench;

	bench.walk ( "4", 1 );

	for ( int32_t i = 0; i < 100; i++ )
		bench.press ( );

	bench.walk ( "6", 2 );
	bench.press ( );
	report.same ( bench.past.count, LATHE_INPUT_MARKS, "only the newest marks are kept" );
	report.expect ( bench.past.entered ( "[4]6", MOTIONS_PUNCH ), "yet a direction held through more presses than that is known to be held since" );

}

void tests::motions_tests ( suite& into ) {

	into.add ( "a_motion_then_a_button_is_a_move", a_motion_then_a_button_is_a_move );
	into.add ( "a_slow_or_broken_motion_is_none", a_slow_or_broken_motion_is_none );
	into.add ( "a_held_direction_charges_a_move", a_held_direction_charges_a_move );
	into.add ( "a_press_is_kept_until_it_can_be_used", a_press_is_kept_until_it_can_be_used );
	into.add ( "a_motion_inside_one_tick_counts", a_motion_inside_one_tick_counts );
	into.add ( "a_long_match_of_presses_keeps_a_charge", a_long_match_of_presses_keeps_a_charge );

}