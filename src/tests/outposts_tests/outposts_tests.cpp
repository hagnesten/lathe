#include "tests/outposts_tests/outposts_tests.h"
#include "tests/shell_tests/shell_tests.h"

void tests::outposts_fit_a_connected_screen ( check& report ) {

	stock::list < os::monitor > screens;
	os::monitor one;

	one.width = 1920;
	one.height = 1080;
	one.work_width = 1920;
	one.work_height = 1040;
	screens.push ( one );

	workshop::dock_box inside = program::outposts_fit ( { 100.0f, 80.0f, 700.0f, 500.0f }, screens );
	workshop::dock_box gone = program::outposts_fit ( { 2600.0f, 200.0f, 700.0f, 500.0f }, screens );
	workshop::dock_box large = program::outposts_fit ( { -50.0f, -50.0f, 5000.0f, 3000.0f }, screens );

	report.expect ( inside.x == 100.0f && inside.y == 80.0f && inside.width == 700.0f && inside.height == 500.0f, "a window that fits stays where it was" );
	report.expect ( gone.x == 1220.0f && gone.y == 200.0f && gone.width == 700.0f, "one from a screen that is gone moves onto the nearest" );
	report.expect ( large.x == 0.0f && large.y == 0.0f && large.width == 1920.0f && large.height == 1040.0f, "one too large shrinks to the room there is" );

}

void tests::outposts_carry_the_mouse_between_windows ( check& report ) {

	shell_bench bench;
	program::outposts kept;
	program::outpost apart;
	os::window main;
	os::window second;

	shell_bench_start ( bench );
	main.x = 100;
	main.y = 100;
	main.width = 1000;
	main.height = 700;
	second.x = 1200;
	second.y = 150;
	second.width = 600;
	second.height = 400;
	apart.key = 2;
	apart.shown = &second;
	kept.open.push ( &apart );

	int32_t away = static_cast < int32_t > ( SHELL_WINDOW_APART * 2.0f * workshop::shell_scale ( bench.made ) );
	os::event got;

	got.kind = os::event_kind::MOUSE_MOVED;
	got.from = &second;
	got.x = 40;
	got.y = 30;
	report.expect ( !program::outposts_event ( kept, bench.made, &main, false, got ) && got.x == away + 40 && got.y == 30, "the mouse in a second window lands on its panels" );
	got.from = &main;
	got.x = 1150;
	got.y = 90;
	program::outposts_event ( kept, bench.made, &main, true, got );
	report.expect ( got.x == away + 50 && got.y == 40, "a drag from the main window reaches the second" );
	got.from = &second;
	got.x = -900;
	got.y = 60;
	program::outposts_event ( kept, bench.made, &main, true, got );
	report.expect ( got.x == 200 && got.y == 110, "and one from the second reaches the main window" );
	got.from = &main;
	got.x = 1150;
	got.y = 90;
	program::outposts_event ( kept, bench.made, &main, false, got );
	report.expect ( got.x == 1150 && got.y == 90, "with no button held the mouse stays with its own window" );
	got.kind = os::event_kind::MOUSE_LEFT;
	got.from = &second;
	report.expect ( program::outposts_event ( kept, bench.made, &main, false, got ), "leaving a window the mouse has already left says nothing" );
	got.from = &main;
	report.expect ( !program::outposts_event ( kept, bench.made, &main, false, got ), "leaving the one it is in does" );

}

void tests::outposts_follow_their_windows ( check& report ) {

	shell_bench bench;
	program::outposts kept;
	program::outpost apart;
	os::window main;
	os::window second;
	os::event got;
	stock::text why;

	shell_bench_start ( bench );

	workshop::dock_layout& layout = bench.made.layout;
	int32_t console = static_cast < int32_t > ( workshop::dock_view::CONSOLE );
	int32_t group = DOCK_NONE;
	int32_t index = 0;

	workshop::dock_show ( layout, static_cast < int32_t > ( workshop::dock_view::SCENE ) );
	workshop::dock_show ( layout, console );

	bool apart_now = workshop::dock_detach ( layout, console, { 1200.0f, 150.0f, 600.0f, 400.0f }, why );

	if ( !report.expect ( apart_now, why.get ( ) ) )
		return;

	apart.key = layout.windows [ 0 ].key;
	apart.shown = &second;
	kept.open.push ( &apart );
	report.expect ( program::outposts_title ( layout, 0 ) == "Console - Lathe", program::outposts_title ( layout, 0 ).get ( ) );
	report.expect ( program::outposts_showing ( kept, bench.made, console, &main ) == &second, "a view is found in the window that shows it" );
	report.expect ( program::outposts_showing ( kept, bench.made, static_cast < int32_t > ( workshop::dock_view::SCENE ), &main ) == &main, "and one in the main window there" );
	report.expect ( program::outposts_focused ( kept, &main ) == &main, "keys go to the main window" );
	second.focused = true;
	report.expect ( program::outposts_focused ( kept, &main ) == &second, "until another is in front" );
	second.x = 1300;
	second.y = 220;
	second.width = 640;
	second.height = 480;
	got.kind = os::event_kind::RESIZED;
	got.from = &second;
	program::outposts_event ( kept, bench.made, &main, false, got );
	report.expect ( layout.windows [ 0 ].place.x == 1300.0f && layout.windows [ 0 ].place.y == 220.0f && layout.windows [ 0 ].place.width == 640.0f && layout.windows [ 0 ].place.height == 480.0f, "the layout keeps where the window was put" );
	second.minimized = true;
	second.width = 160;
	program::outposts_event ( kept, bench.made, &main, false, got );
	report.expect ( layout.windows [ 0 ].place.width == 640.0f, "a minimized one keeps the place it goes back to" );
	got.kind = os::event_kind::CLOSE_REQUESTED;
	report.expect ( program::outposts_event ( kept, bench.made, &main, false, got ) && layout.windows.empty ( ), "closing the window ends it" );
	report.expect ( workshop::dock_where ( layout, console, group, index ) && workshop::dock_window_of ( layout, group ) == DOCK_NONE, "and puts its view back in the main window" );
	got.from = &main;
	report.expect ( !program::outposts_event ( kept, bench.made, &main, false, got ), "closing the main window is left to the editor" );

}

void tests::outposts_tests ( suite& into ) {

	into.add ( "outposts_fit_a_connected_screen", outposts_fit_a_connected_screen );
	into.add ( "outposts_carry_the_mouse_between_windows", outposts_carry_the_mouse_between_windows );
	into.add ( "outposts_follow_their_windows", outposts_follow_their_windows );

}