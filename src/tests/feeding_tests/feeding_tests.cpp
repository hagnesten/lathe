#include "tests/feeding_tests/feeding_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/window_tests/window_tests.h"
#include "tests/window_input_tests/window_input_tests.h"
#include "os/window/window_input/window_input.h"
#include "program/feeding/feeding.h"
#include "program/editing/editing.h"
#include "workshop/views/content/content.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "input/maps/maps.h"
#include "input/moments/moments.h"

void tests::feeding_reads_steps_and_refuses_mistakes ( check& report ) {

	stock::text root;
	stock::list < program::feed_step > steps;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "lathe-feeding", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text good = stock::path_join ( root, "good.lines" );
	stock::text bad = stock::path_join ( root, "bad.lines" );
	const char* written = "lathe feed 1\nat 3 click 120 40\nat 5 type \"Spark run\"\nat 6 key Ctrl+S\nat 7 wheel 10 20 -2\nat 8 press 5 6 right\nat 9 grab \"out.png\"\nat 9 probe\nat 10 turn -30 4\nat 11 window 2\n";
	const char* broken = "lathe feed 1\nat 3 jump 1 2\n";

	os::file_replace ( good, written, stock::length ( written ) );
	os::file_replace ( bad, broken, stock::length ( broken ) );

	bool read = program::feeding_read ( good, steps, why );

	report.expect ( read && steps.count ( ) == 9, why.empty ( ) ? "a feed is read one step a line" : why.get ( ) );

	if ( read && steps.count ( ) == 9 ) {

		report.expect ( steps [ 0 ].frame == 3 && steps [ 0 ].kind == FEEDING_CLICK && steps [ 0 ].x == 120 && steps [ 0 ].y == 40, "with its frame, what it does and where" );
		report.expect ( steps [ 1 ].kind == FEEDING_TYPE && steps [ 1 ].words == "Spark run", "quoted words keep their spaces" );
		report.expect ( steps [ 2 ].kind == FEEDING_KEY && steps [ 2 ].pressed == os::key::S && ( steps [ 2 ].modifiers & WINDOW_MODIFIER_CONTROL ) != 0, "keys carry Ctrl, Shift and Alt" );
		report.expect ( steps [ 3 ].kind == FEEDING_WHEEL && steps [ 3 ].amount == -2.0f && steps [ 4 ].button == os::mouse_button::RIGHT, "wheels turn and buttons can be the right one" );
		report.expect ( steps [ 5 ].kind == FEEDING_GRAB && steps [ 6 ].kind == FEEDING_PROBE, "grabs and probes look at the window" );
		report.expect ( steps [ 7 ].kind == FEEDING_TURN && steps [ 7 ].x == -30 && steps [ 7 ].y == 4, "and turns move the mouse by so much" );
		report.expect ( steps [ 8 ].kind == FEEDING_WINDOW && steps [ 8 ].x == 2, "a window step names the window that takes the ones after it" );

	}

	report.expect ( !program::feeding_read ( bad, steps, why ) && why.find ( ":2:" ) >= 0, "an unknown step is refused at its line" );
	os::folder_remove_tree ( root );

}

void tests::feeding_keeps_a_click_inside_one_batch ( check& report ) {

	gui::pointer_state pointer;
	program::editing_buttons buttons;
	os::event down;
	os::event up;

	down.kind = os::event_kind::MOUSE_DOWN;
	up.kind = os::event_kind::MOUSE_UP;
	program::editing_button ( pointer, buttons, down );
	program::editing_button ( pointer, buttons, up );
	report.expect ( pointer.down, "a press and its release in one batch keep the button down for one frame" );
	program::editing_settle ( pointer, buttons );
	report.expect ( !pointer.down, "and let it go after that frame, so the click lands" );

	program::editing_button ( pointer, buttons, down );
	program::editing_settle ( pointer, buttons );
	program::editing_button ( pointer, buttons, up );
	report.expect ( !pointer.down, "a release in a later batch lets go at once" );

	down.button = os::mouse_button::RIGHT;
	up.button = os::mouse_button::RIGHT;
	program::editing_settle ( pointer, buttons );
	program::editing_button ( pointer, buttons, down );
	program::editing_button ( pointer, buttons, up );
	report.expect ( pointer.panning && pointer.right, "the right button is kept the same way" );
	program::editing_settle ( pointer, buttons );
	report.expect ( !pointer.panning && !pointer.right, "and let go after the frame" );

}

void tests::feeding_menus_and_files_carry_icons ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	stock::list < workshop::menu_entry > entries;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	workshop::shell_menu_entries ( made, stock::text ( "Entity" ), entries );

	bool created = false;
	bool cube = false;
	bool camera = false;
	bool point = false;

	for ( const workshop::menu_entry& one : entries ) {

		created = created || ( one.words == "Create entity" && one.shape == gui::glyph::ADD );
		cube = cube || ( one.words.find ( "Cube" ) >= 0 && one.shape == gui::glyph::BOX );
		camera = camera || ( one.words.find ( "Camera" ) >= 0 && one.shape == gui::glyph::CAMERA );
		point = point || ( one.words.find ( "Point light" ) >= 0 && one.shape == gui::glyph::LIGHT );

	}

	report.expect ( created && cube && camera, "menu entries carry an icon for their action or choice" );
	report.expect ( point, "a choice's underscores read as spaces, so Point light is offered with the light icon" );
	report.expect ( workshop::shell_action_glyph ( *workshop::actions_find ( bench.registry, "view_show" ), stock::text ( "console" ) ) == gui::glyph::CONSOLE, "a view's entry shows the view's icon" );
	report.expect ( workshop::shell_action_glyph ( *workshop::actions_find ( bench.registry, "field_set" ), stock::text ( ) ) == gui::glyph::BLANK, "and an action without one keeps the room blank" );

	gui::glyph shape = gui::glyph::FILE;
	float source [ 4 ] = { };
	float header [ 4 ] = { };

	report.expect ( workshop::views_content_mark ( stock::text ( "rules.cpp" ), workshop::listing_kind::CODE, shape, source ) && shape == gui::glyph::SOURCE, "a source file has its own mark" );
	report.expect ( workshop::views_content_mark ( stock::text ( "rules.h" ), workshop::listing_kind::CODE, shape, header ) && shape == gui::glyph::HEADER && header [ 0 ] != source [ 0 ], "a header has another, in another color" );
	report.expect ( workshop::views_content_mark ( stock::text ( "look.shade" ), workshop::listing_kind::CODE, shape, header ) && shape == gui::glyph::SHADER, "and a shader another" );

}

void tests::feeding_holds_keys_and_ticks_with_frames ( check& report ) {

	stock::list < program::feed_step > steps;
	stock::list < stock::text > words;
	program::feed_step step;
	stock::text why;

	auto line = [ & ] ( const char* letters ) {

		words.clear ( );
		program::feeding_split ( letters, stock::length ( letters ), words );

		return program::feeding_line ( words, step, why );

	};

	report.expect ( line ( "at 4 hold Alt" ) && step.kind == FEEDING_HOLD && step.pressed == os::key::ALT_LEFT, "hold takes a key and keeps it down" );
	report.expect ( line ( "at 9 let Alt" ) && step.kind == FEEDING_LET && step.pressed == os::key::ALT_LEFT, "let lets it go" );
	report.expect ( line ( "at 5 hold W" ) && step.pressed == os::key::W && line ( "at 5 hold Shift" ) && step.pressed == os::key::SHIFT_LEFT && line ( "at 5 hold Ctrl" ) && step.pressed == os::key::CONTROL_LEFT, "letters and the other modifiers can be held too" );
	report.expect ( !line ( "at 5 hold Ctrl+S" ) && !line ( "at 5 let" ) && !line ( "at 5 hold Nothing" ), "a chord, no key or an unknown key is refused" );

	os::window* opened = os::window_open ( window_quiet ( 200, 120 ) );

	if ( report.expect ( opened != nullptr, "a hidden window opens" ) ) {

		stock::list < os::event > got;
		int32_t x = 0;
		int32_t y = 0;

		window_input_collect ( opened, got );
		line ( "at 1 hold Alt" );
		program::feeding_push ( opened, step, x, y );
		window_input_collect ( opened, got );
		report.expect ( os::key_down ( opened, os::key::ALT_LEFT ) && got.count ( ) == 1 && got [ 0 ].kind == os::event_kind::KEY_DOWN && got [ 0 ].fed && got [ 0 ].pressed == os::key::ALT_LEFT, "a held key is down for the editor's own checks, as a real one would be, and its press is fed" );

		line ( "at 2 key A" );
		program::feeding_push ( opened, step, x, y );
		window_input_collect ( opened, got );
		report.expect ( os::key_down ( opened, os::key::ALT_LEFT ) && got.count ( ) == 2 && ( got [ 0 ].modifiers & WINDOW_MODIFIER_ALT ) == 0, "it stays down across later steps" );

		line ( "at 3 let Alt" );
		program::feeding_push ( opened, step, x, y );
		window_input_collect ( opened, got );
		report.expect ( !os::key_down ( opened, os::key::ALT_LEFT ) && got.count ( ) == 1 && got [ 0 ].kind == os::event_kind::KEY_UP, "and let goes of it" );

		line ( "at 4 press 20 30 right" );
		program::feeding_push ( opened, step, x, y );
		window_input_collect ( opened, got );
		report.expect ( os::mouse_down ( opened, os::mouse_button::RIGHT ) && !os::mouse_down ( opened, os::mouse_button::LEFT ), "a pressed mouse button is down too, and only that one" );

		line ( "at 5 release 20 30 right" );
		program::feeding_push ( opened, step, x, y );
		window_input_collect ( opened, got );
		report.expect ( !os::mouse_down ( opened, os::mouse_button::RIGHT ), "until it is released" );
		os::window_close ( opened );

	}

	report.same ( program::feeding_elapsed ( true, 7812500ll, 5000000000ll, 1000000000ll ), 7812500ll, "a fed frame plays one tick at the project's own rate, whatever the clock says" );
	report.same ( program::feeding_elapsed ( false, 7812500ll, 5000000000ll, 1000000000ll ), 4000000000ll, "while real use follows the clock" );

}

void tests::feeding_turns_the_aim_of_a_game_with_the_mouse ( check& report ) {

	const char* text = "lathe actions 1\naction look stick look\nbind look motion scale 0.01\n";
	const int64_t tick = 10000000;
	input::action_map map;
	input::action_player player;
	input::device_frame held;
	lathe::input out;
	program::feed_step step;
	stock::text why;
	os::event got;
	int32_t x = 70;
	int32_t y = 80;

	if ( !report.expect ( input::maps_read ( text, stock::length ( text ), map, why ), why.get ( ) ) )
		return;

	os::events_begin ( );
	step.kind = FEEDING_TURN;
	step.x = 30;
	step.y = -20;
	program::feeding_push ( nullptr, step, x, y );
	report.expect ( x == 70 && y == 80, "a turn leaves the pointer where it was" );
	report.expect ( os::event_next ( got ) && got.fed && program::feeding_input ( got ) && input::stamps_note ( held.changes, got ), "and reaches the game's input as the mouse's own movement" );
	input::stamps_window ( held.changes, got.time - tick / 2, tick );
	input::actions_sample ( map, player, held, got.time + tick / 2 );
	input::moments_fill ( map, player, held, { true, LATHE_INPUT_EVENTS, input::actions_rules ( map ) }, 0.01, out );
	report.close ( out.aim.x, 0.3f, 0.0001f, "30 steps to the right turn 0.3 to the right" );
	report.close ( out.aim.y, 0.2f, 0.0001f, "and 20 up look up by 0.2" );
	os::events_end ( );

}

void tests::feeding_tests ( suite& into ) {

	into.add ( "feeding_holds_keys_and_ticks_with_frames", feeding_holds_keys_and_ticks_with_frames );
	into.add ( "feeding_keeps_a_click_inside_one_batch", feeding_keeps_a_click_inside_one_batch );
	into.add ( "feeding_menus_and_files_carry_icons", feeding_menus_and_files_carry_icons );
	into.add ( "feeding_reads_steps_and_refuses_mistakes", feeding_reads_steps_and_refuses_mistakes );
	into.add ( "feeding_turns_the_aim_of_a_game_with_the_mouse", feeding_turns_the_aim_of_a_game_with_the_mouse );

}