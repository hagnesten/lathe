#include "tests/scripted_tests/scripted_tests.h"
#include "tests/subtick_tests/subtick_tests.h"
#include "input/scripted/scripted.h"
#include "stock/math/scalar/scalar.h"

void tests::scripted_presses_reach_the_game_at_their_moment ( check& report ) {

	const char* actions = "lathe actions 1\naction move stick move\naction look stick look\naction fire button 0\naction jump button 1\nbind move stick left_x left_y\nbind look motion scale 0.001\nbind fire key \"J\"\nbind jump pad south pad_number 2\n";
	const char* letters = "lathe presses 1\nat 0.0125 press key \"J\"\nat 0.02 release key \"J\"\nat 0.03 move left_x 0.5\nat 0.05 turn 100 -20\nat 0.055 press pad south pad_number 2\nat 0.2 quit\n";
	input::scripted_presses script;
	subtick_bench bench;
	stock::text why;
	lathe::input ticks [ 3 ];

	if ( !report.expect ( input::maps_read ( actions, stock::length ( actions ), bench.map, why ) && input::scripted_read ( letters, stock::length ( letters ), script, why ), why.get ( ) ) )
		return;

	for ( lathe::input& one : ticks ) {

		input::scripted_play ( script, SUBTICK_START, bench.now + 25000000, bench.frame );
		one = bench.tick ( 25000000 );

	}

	report.expect ( ticks [ 0 ].event_count == 2 && ticks [ 0 ].events [ 0 ].fraction == 0.5f && subtick_near ( ticks [ 0 ].events [ 1 ].fraction, 0.8, 2.0e-5 ) && ticks [ 0 ].buttons == 0, "a key down for 7.5 ms is pressed and let go inside the first 25 ms tick, halfway and at 0.8" );
	report.expect ( ticks [ 1 ].move.x == 0.5f && ticks [ 1 ].start_move.x == 0.0f, "the stick goes half to the right during the second" );
	report.expect ( subtick_near ( ticks [ 2 ].aim.x, 0.1, 1.0e-6 ) && subtick_near ( ticks [ 2 ].aim.y, 0.02, 1.0e-6 ) && ticks [ 2 ].pressed == 2, "and in the third the mouse turns the aim and pad 2 jumps" );
	report.expect ( script.quit == 200000000 && script.next == 5 && bench.frame.connected [ 2 ] && !bench.frame.connected [ 1 ], "only the pads it names are plugged in" );

}

void tests::a_presses_file_says_what_is_wrong ( check& report ) {

	const char* wrong [ 9 ] [ 2 ] = {
		{ "lathe actions 1\n", "line 1: not a Lathe presses file" },
		{ "lathe presses 1\nat 1 press key \"Sideways\"\n", "line 2: there is no key named \"Sideways\"" },
		{ "lathe presses 1\nat 1 press key \"A\"\nat 0.5 release key \"A\"\n", "line 3: the lines go on in time, and this one goes back" },
		{ "lathe presses 1\nat -1 quit\n", "line 2: a time is from 0 to 86400 seconds" },
		{ "lathe presses 1\nin 1 quit\n", "line 2: a line starts with at and a time in seconds" },
		{ "lathe presses 1\nat 1 wave\n", "line 2: after the time comes press, release, move, turn or quit" },
		{ "lathe presses 1\nat 1 move left_x 2\n", "line 2: an axis is moved to -1 to 1" },
		{ "lathe presses 1\nat 1 press pad south pad_number 8\n", "line 2: a pad number is 0 to 7" },
		{ "lathe presses 1\nat 1 press mouse left right\n", "line 2: more follows than this line takes" }
	};

	for ( const auto& each : wrong ) {

		input::scripted_presses script;
		stock::text why;
		bool read = input::scripted_read ( each [ 0 ], stock::length ( each [ 0 ] ), script, why );

		report.expect ( !read && why == each [ 1 ], why.empty ( ) ? each [ 0 ] : why.get ( ) );

	}

}

void tests::scripted_tests ( suite& into ) {

	into.add ( "scripted_presses_reach_the_game_at_their_moment", scripted_presses_reach_the_game_at_their_moment );
	into.add ( "a_presses_file_says_what_is_wrong", a_presses_file_says_what_is_wrong );

}