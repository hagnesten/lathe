#include "tests/reopening_tests/reopening_tests.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"

void tests::reopening_keeps_the_window_place ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-window", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text file = stock::path_join ( root, REOPENING_FILE );
	program::window_frame read;

	report.expect ( !program::reopening_read ( file, read ), "with no file yet there is no place to go back to" );

	program::window_frame kept = { -1200, 40, 1500, 820, true };

	report.expect ( program::reopening_keep ( file, kept ) && program::reopening_read ( file, read ) && read == kept, "the place, size and maximized state read back, left of the first screen too" );

	os::window shown;

	shown.x = 10;
	shown.y = 20;
	shown.width = 2560;
	shown.height = 1400;
	shown.maximized = true;

	program::window_frame now = program::reopening_of ( shown, { 100, 90, 1300, 800, false } );

	report.expect ( now == program::window_frame { 100, 90, 1300, 800, true }, "a maximized window keeps the size it goes back to" );
	shown.minimized = true;
	shown.maximized = false;
	report.expect ( program::reopening_of ( shown, now ) == now, "and a minimized one keeps what it had" );
	os::folder_remove_tree ( root );

}

void tests::reopening_fits_a_connected_screen ( check& report ) {

	stock::list < os::monitor > screens;
	os::monitor one;

	one.width = 1920;
	one.height = 1080;
	one.work_width = 1920;
	one.work_height = 1040;
	screens.push ( one );

	program::window_frame inside = { 100, 100, 1200, 700, false };

	report.expect ( program::reopening_fit ( inside, screens ) == inside, "a window that fits stays where it was" );
	report.expect ( program::reopening_fit ( { 2500, 300, 1200, 700, false }, screens ) == program::window_frame { 720, 300, 1200, 700, false }, "one from a screen that is gone moves onto the nearest" );
	report.expect ( program::reopening_fit ( { 0, 0, 3840, 2000, true }, screens ) == program::window_frame { 0, 0, 1920, 1040, true }, "one too large shrinks to the room above the taskbar" );

}

void tests::reopening_waits_for_a_change_to_settle ( check& report ) {

	program::reopening_state state;
	workshop::dock_layout layout;
	program::window_frame frame = { 100, 100, 1200, 700, false };

	workshop::dock_workspace_2d ( layout );
	program::reopening_start ( state, frame, layout, 0 );
	report.expect ( !program::reopening_settled ( state, frame, layout, false, REOPENING_SETTLE * 4 ), "nothing is saved while nothing changes" );

	frame.x = 300;
	report.expect ( !program::reopening_settled ( state, frame, layout, false, REOPENING_SETTLE * 5 ) && !program::reopening_settled ( state, frame, layout, false, REOPENING_SETTLE * 5 + 1 ), "a move is not saved at once" );
	report.expect ( program::reopening_settled ( state, frame, layout, false, REOPENING_SETTLE * 6 ), "but half a second after it stops" );

	state.kept = state.seen;
	workshop::dock_workspace_code ( layout );
	report.expect ( !program::reopening_settled ( state, frame, layout, true, REOPENING_SETTLE * 7 ) && !program::reopening_settled ( state, frame, layout, true, REOPENING_SETTLE * 9 ), "a panel still being dragged waits" );
	report.expect ( program::reopening_settled ( state, frame, layout, false, REOPENING_SETTLE * 10 ), "and is saved once it is let go" );

}

void tests::reopening_tests ( suite& into ) {

	into.add ( "reopening_keeps_the_window_place", reopening_keeps_the_window_place );
	into.add ( "reopening_fits_a_connected_screen", reopening_fits_a_connected_screen );
	into.add ( "reopening_waits_for_a_change_to_settle", reopening_waits_for_a_change_to_settle );

}