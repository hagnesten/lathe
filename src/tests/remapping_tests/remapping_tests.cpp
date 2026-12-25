#include "tests/remapping_tests/remapping_tests.h"
#include "gui/game/controls/controls.h"
#include "ship/controls/controls.h"
#include "input/maps/maps.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/interface/interface.h"
#include "play/session/session.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "world/resources/resources.h"

bool tests::remapping_bench::open ( check& report ) {

	stock::text why;

	if ( !report.expect ( input::maps_read ( REMAPPING_ACTIONS, stock::length ( REMAPPING_ACTIONS ), map, why ), why.get ( ) ) )
		return false;

	input::remapping_start ( desk, map );

	return true;

}

void tests::remapping_bench::tap ( input::change_kind kind, int32_t code ) {

	input::device_change one;

	frame.changes.count = 0;
	one.kind = kind;
	one.code = code;
	one.down = true;
	one.after = 1.0f;
	one.time = ++now;
	input::stamps_add ( frame.changes, one );
	one.down = false;
	one.before = 1.0f;
	one.after = 0.0f;
	one.time = ++now;
	input::stamps_add ( frame.changes, one );
	input::remapping_listen ( desk, frame );

}

void tests::remapping_bench::key ( const char* name ) {

	tap ( input::change_kind::KEY, static_cast < int32_t > ( input::devices_key_named ( name ) ) );

}

void tests::remapping_bench::rest ( ) {

	frame.changes.count = 0;
	input::remapping_listen ( desk, frame );

}

stock::text tests::remapping_bench::bound ( const char* action, bool pad, int32_t index ) {

	stock::list < input::remap_slot > slots;
	input::binding held;
	int32_t found = input::actions_find ( map, action );

	input::remapping_slots ( map.actions [ found ], found, pad, slots );

	return input::remapping_at ( map, slots [ index ], held ) ? input::remapping_words ( held, os::pad_family::XINPUT ) : stock::text ( "nothing" );

}

void tests::remapping_bench::wait ( const char* action, bool pad, int32_t index ) {

	stock::list < input::remap_slot > slots;
	int32_t found = input::actions_find ( map, action );

	input::remapping_slots ( map.actions [ found ], found, pad, slots );
	input::remapping_wait ( desk, slots [ index ] );

}

void tests::a_pressed_control_takes_the_place_of_another ( check& report ) {

	remapping_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.key ( "F" );
	report.expect ( bench.bound ( "dash", false, 0 ) == "Space" && !bench.desk.changed, "a key pressed while nothing waits changes nothing" );

	bench.wait ( "dash", false, 0 );
	bench.key ( "F" );
	report.expect ( bench.bound ( "dash", false, 0 ) == "F" && bench.bound ( "dash", true, 0 ) == "A" && bench.desk.changed, "a key that was down and up again within one frame is caught, and the pad keeps its button" );

	bench.wait ( "move", false, 2 );
	bench.key ( "I" );
	report.expect ( bench.bound ( "move", false, 0 ) == "A" && bench.bound ( "move", false, 2 ) == "I" && bench.bound ( "move", false, 3 ) == "S", "one direction of four keys changes alone" );

	bench.wait ( "use", false, 0 );
	bench.tap ( input::change_kind::MOUSE, 1 );
	report.expect ( bench.bound ( "use", false, 0 ) == "Right mouse button", "a mouse button serves a button" );

	bench.wait ( "move", false, 0 );
	bench.tap ( input::change_kind::MOUSE, 1 );
	report.expect ( !input::remapping_waits ( bench.desk ) && bench.bound ( "move", false, 0 ) == "A", "but not a direction, where it stops the waiting" );

	bench.wait ( "look", true, 0 );
	bench.tap ( input::change_kind::PAD_BUTTON, static_cast < int32_t > ( os::pad_button::NORTH ) );
	report.expect ( input::remapping_waits ( bench.desk ), "a stick waits for a stick" );
	bench.tap ( input::change_kind::PAD_AXIS, static_cast < int32_t > ( os::pad_axis::LEFT_Y ) );
	report.expect ( input::remapping_asks ( bench.desk ) && bench.desk.taken.action == input::actions_find ( bench.map, "move" ), "and the left stick is found to be in use by move" );
	input::remapping_swap ( bench.desk );
	report.expect ( bench.bound ( "look", true, 0 ) == "Left stick" && bench.bound ( "move", true, 0 ) == "Right stick" && bench.map.actions [ 0 ].bindings [ 1 ].flip_y && bench.map.actions [ 0 ].bindings [ 1 ].dead == 0.2f, "swapped, the sticks trade places and each action keeps its own dead zone and direction" );

}

void tests::a_control_in_use_is_swapped_or_left_alone ( check& report ) {

	remapping_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.wait ( "dash", false, 0 );
	bench.key ( "E" );
	report.expect ( input::remapping_asks ( bench.desk ) && bench.desk.taken.action == input::actions_find ( bench.map, "use" ) && bench.bound ( "dash", false, 0 ) == "Space" && !bench.desk.changed, "a key that use has names use and changes nothing yet" );
	input::remapping_cancel ( bench.desk );
	report.expect ( bench.bound ( "dash", false, 0 ) == "Space" && bench.bound ( "use", false, 0 ) == "E" && !bench.desk.changed, "canceled, both keep what they had" );

	bench.wait ( "dash", false, 0 );
	bench.key ( "E" );
	input::remapping_swap ( bench.desk );
	report.expect ( bench.bound ( "dash", false, 0 ) == "E" && bench.bound ( "use", false, 0 ) == "Space", "swapped, each has the other's key" );

	bench.wait ( "use", false, 0 );
	bench.tap ( input::change_kind::MOUSE, 0 );
	bench.wait ( "use", false, 0 );
	bench.key ( "W" );
	input::remapping_swap ( bench.desk );
	report.expect ( bench.bound ( "use", false, 0 ) == "W" && bench.bound ( "move", false, 2 ) == "nothing" && bench.bound ( "move", false, 3 ) == "S", "a direction cannot take the mouse button in return, so it is left without a key" );

	input::remapping_reset ( bench.desk, ACTIONS_NONE );
	report.expect ( bench.bound ( "dash", false, 0 ) == "Space" && bench.bound ( "use", false, 0 ) == "E" && bench.bound ( "move", false, 2 ) == "W", "a reset brings the game's own controls back" );

}

void tests::escape_and_the_other_device_stop_the_waiting ( check& report ) {

	remapping_bench bench;

	if ( !bench.open ( report ) )
		return;

	bench.wait ( "dash", false, 0 );
	report.expect ( input::remapping_busy ( bench.desk ), "while a slot waits, input is kept from the game" );
	bench.key ( "Escape" );
	report.expect ( !input::remapping_waits ( bench.desk ) && input::remapping_busy ( bench.desk ) && bench.bound ( "dash", false, 0 ) == "Space", "Escape stops the waiting, and the press itself goes nowhere else" );
	bench.rest ( );
	report.expect ( !input::remapping_busy ( bench.desk ), "from the next frame the game has its input back" );

	bench.wait ( "dash", true, 0 );
	bench.key ( "Escape" );
	report.expect ( !input::remapping_waits ( bench.desk ), "Escape also stops the waiting for a pad" );

	bench.wait ( "dash", false, 0 );
	bench.tap ( input::change_kind::PAD_BUTTON, static_cast < int32_t > ( os::pad_button::EAST ) );
	report.expect ( !input::remapping_waits ( bench.desk ) && !bench.desk.changed, "and a pad button stops the waiting for a key, so a player without a keyboard gets out too" );

	input::device_change held;

	bench.wait ( "dash", false, 0 );
	held.code = static_cast < int32_t > ( input::devices_key_named ( "G" ) );
	held.down = true;
	held.time = ++bench.now;
	bench.frame.changes.count = 0;
	input::stamps_add ( bench.frame.changes, held );
	bench.frame.keys [ held.code ] = true;
	input::remapping_listen ( bench.desk, bench.frame );
	bench.rest ( );

	bool kept = input::remapping_busy ( bench.desk );

	bench.frame.keys [ held.code ] = false;
	input::remapping_listen ( bench.desk, bench.frame );
	report.expect ( kept && !input::remapping_busy ( bench.desk ) && bench.bound ( "dash", false, 0 ) == "G", "a caught key that is still down does not dash until it was let go" );

}

void tests::changed_controls_are_kept_as_differences ( check& report ) {

	remapping_bench bench;
	remapping_bench later;
	stock::lines_writer out;
	stock::text why;

	if ( !bench.open ( report ) || !later.open ( report ) )
		return;

	bench.wait ( "dash", false, 0 );
	bench.key ( "F" );
	bench.wait ( "use", false, 0 );
	bench.key ( "W" );
	input::remapping_swap ( bench.desk );
	input::remapping_changes ( bench.desk, out );
	report.expect ( stock::equal ( out.out.get ( ), "lathe actions 1\naction move stick move\naction dash button 0\naction use button 1\nbind move keys \"A\" \"D\" \"E\" \"S\"\nbind move stick left_x left_y dead 0.2 flip_y\nbind dash key \"F\"\nbind dash pad south\nbind use key \"W\"\nbind use pad west\n" ), out.out.get ( ) );

	later.map.actions [ 3 ].bindings [ 0 ].scale = 0.005f;
	later.map.actions.remove ( 2 );
	later.desk.shipped = later.map;
	report.expect ( input::remapping_read ( later.desk, out.out.get ( ), out.out.size ( ), why ), why.get ( ) );
	report.expect ( later.bound ( "dash", false, 0 ) == "F" && later.bound ( "move", false, 2 ) == "E" && later.map.actions.count ( ) == 3 && later.map.actions [ 2 ].bindings [ 0 ].scale == 0.005f, "a later version of the game takes the changes to actions it still has and keeps its own new values" );

}

void tests::damaged_controls_files_change_nothing ( check& report ) {

	remapping_bench bench;
	stock::text folder;
	stock::text why;
	play::play_state play;
	stock::random_state numbers = stock::random_seeded ( 7 );
	int32_t whole = 0;

	if ( !bench.open ( report ) || !report.expect ( os::folder_temp_make ( "controls", folder ) == os::file_error::NONE && play::play_controls ( play, REMAPPING_ACTIONS, stock::length ( REMAPPING_ACTIONS ), why ), "a folder and a game with actions" ) )
		return;

	stock::text path = stock::path_join ( folder, CONTROLS_FILE );
	const char* broken = "lathe actions 1\naction dash button 0\nbind dash key \"Spcae\"\n";

	report.expect ( ship::controls_load ( play, path, why ), "no file is no problem" );
	os::file_save ( path, broken, stock::length ( broken ) );
	report.expect ( !ship::controls_load ( play, path, why ) && why.ends ( "there is no key named \"Spcae\"" ) && !input::actions_down ( play.controls.actions [ 1 ].bindings [ 0 ], bench.frame ) && input::remapping_alike ( play.controls.actions [ 1 ], bench.map.actions [ 1 ] ), "a file that does not read says why and leaves the game's controls" );

	for ( int32_t i = 0; i < 4000; i++ ) {

		stock::text letters ( REMAPPING_ACTIONS );
		stock::list < char > bytes;

		bytes.add ( letters.get ( ), letters.size ( ) );

		for ( int32_t c = 0; c <= i % 3; c++ )
			bytes [ static_cast < int32_t > ( stock::random_below ( numbers, static_cast < uint32_t > ( bytes.count ( ) ) ) ) ] = static_cast < char > ( stock::random_below ( numbers, i % 2 == 0 ? 128 : 256 ) );

		remapping_bench fresh;

		if ( !fresh.open ( report ) )
			return;

		if ( !input::remapping_read ( fresh.desk, bytes.data ( ), bytes.count ( ), why ) )
			continue;

		whole++;

		for ( int32_t a = 0; a < fresh.map.actions.count ( ); a++ ) {

			stock::list < input::remap_row > rows;

			input::remapping_rows ( fresh.map, a, rows );

			for ( const input::remap_row& row : rows ) {

				if ( row.keys.action == ACTIONS_NONE )
					continue;

				input::remapping_wait ( fresh.desk, row.keys );
				fresh.key ( "P" );
				input::remapping_swap ( fresh.desk );

			}

		}

	}

	report.expect ( whole > 0 && whole < 4000, "of 4000 damaged files some read and some do not, and each one that reads can still be bound" );
	os::folder_remove_tree ( folder );

}

void tests::remapping_frame ( interface_bench& bench, float x, float y, bool down ) {

	bench.on.pointer.inside = x >= 0.0f;
	bench.on.pointer.x = x;
	bench.on.pointer.y = y;
	bench.on.pointer.down = down;
	gui::stage_begin ( bench.on, &bench.font, 1u, 1280.0f, 720.0f );
	bench.screen.controls ( );
	gui::stage_end ( bench.on );

}

void tests::remapping_click ( interface_bench& bench, const char* words ) {

	const gui::node* found = interface_find ( bench.on, gui::node_kind::BUTTON, words );

	if ( !found )
		return;

	float x = found->x + found->width * 0.5f;
	float y = found->y + found->height * 0.5f;

	remapping_frame ( bench, x, y, false );
	remapping_frame ( bench, x, y, true );
	remapping_frame ( bench, x, y, false );
	remapping_frame ( bench, x, y, false );

}

void tests::the_controls_list_binds_by_mouse_and_keys ( check& report ) {

	remapping_bench bench;
	interface_bench shown;

	if ( !bench.open ( report ) || !report.expect ( interface_bench_start ( shown ), "the pixel font opens" ) )
		return;

	shown.on.desk = &bench.desk;
	remapping_frame ( shown, -1.0f, -1.0f, false );

	const char* wanted [ 11 ] = { "A", "D", "W", "S", "Left stick", "Space", "South", "E", "West", "Right stick", "Reset all" };
	bool all = true;

	for ( const char* one : wanted )
		all = all && interface_find ( shown.on, gui::node_kind::BUTTON, one ) != nullptr;

	report.expect ( all, "every key, button and stick of the game has its place in the list" );

	remapping_click ( shown, "Space" );
	report.expect ( input::remapping_waits ( bench.desk ) && interface_find ( shown.on, gui::node_kind::BUTTON, "Press a key" ), "a click on the key of dash waits for another" );
	bench.key ( "E" );
	remapping_frame ( shown, -1.0f, -1.0f, false );
	bench.rest ( );
	remapping_frame ( shown, -1.0f, -1.0f, false );
	report.expect ( interface_find ( shown.on, gui::node_kind::BUTTON, "Swap?" ) && interface_find ( shown.on, gui::node_kind::TEXT, "E is already used by Use" ), "a key in use says what uses it" );
	remapping_click ( shown, "Swap" );
	report.expect ( bench.bound ( "dash", false, 0 ) == "E" && bench.bound ( "use", false, 0 ) == "Space" && !input::remapping_asks ( bench.desk ), "and Swap trades them" );

	remapping_click ( shown, "E" );
	bench.key ( "Space" );
	remapping_frame ( shown, -1.0f, -1.0f, false );
	remapping_frame ( shown, -1.0f, -1.0f, false );
	shown.on.keys.escape = true;
	shown.on.screens.push ( stock::text ( "options" ) );
	bench.rest ( );
	remapping_frame ( shown, -1.0f, -1.0f, false );
	report.expect ( !input::remapping_asks ( bench.desk ) && shown.on.screens.count ( ) == 1 && bench.bound ( "dash", false, 0 ) == "E", "Escape at the question cancels it without closing the screen" );
	shown.on.screens.clear ( );

	remapping_click ( shown, "A" );
	bench.tap ( input::change_kind::MOUSE, 0 );
	report.expect ( !input::remapping_waits ( bench.desk ) && bench.bound ( "move", false, 0 ) == "A", "a click beside the list stops the waiting for a key of a direction, which takes no mouse button" );
	bench.rest ( );

	remapping_click ( shown, "E" );
	gui::stage_begin ( shown.on, &shown.font, 1u, 1280.0f, 720.0f );
	gui::stage_end ( shown.on );
	report.expect ( !input::remapping_waits ( bench.desk ), "a list that is no longer shown stops waiting" );

	bench.rest ( );
	remapping_frame ( shown, -1.0f, -1.0f, false );
	remapping_click ( shown, "Reset all" );
	report.expect ( bench.bound ( "dash", false, 0 ) == "Space" && bench.bound ( "use", false, 0 ) == "E", "and Reset all brings the game's own back" );

}

void tests::a_key_pressed_for_a_binding_stays_out_of_the_game ( check& report ) {

	const char* text = "lathe actions 1\naction jump button 0\naction use button 1\nbind jump key \"Space\"\nbind use key \"E\"\n";
	const int64_t tick = 10000000;
	world::world authored;
	stock::list < code::module_entry > none;
	stock::list < input::remap_slot > slots;
	play::play_state played;
	input::device_frame held;
	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_controls ( played, text, stock::length ( text ), why ) && play::play_start ( played, authored, none ), why.get ( ) ) )
		return;

	auto turn = [ & ] ( bool down, int64_t at ) {

		input::device_change one;

		one.kind = input::change_kind::KEY;
		one.code = static_cast < int32_t > ( os::key::E );
		one.down = down;
		one.time = at;
		input::stamps_add ( held.changes, one );
		input::devices_apply ( held, one, true );
		input::remapping_listen ( played.desk, held );

	};

	auto used = [ & ] ( int64_t from ) {

		input::stamps_window ( held.changes, from, tick );
		play::play_tick ( played, &held );
		input::stamps_prune ( held.changes, from + tick );

		return ( reinterpret_cast < const lathe::input* > ( world::resource_read ( *played.in, played.in->types.input ) )->pressed & 2u ) != 0;

	};

	input::remapping_slots ( played.controls.actions [ 0 ], 0, false, slots );
	input::remapping_wait ( played.desk, slots [ 0 ] );
	turn ( true, 2 * tick + 3000000 );
	turn ( false, 2 * tick + 4000000 );
	input::remapping_listen ( played.desk, held );
	report.expect ( input::remapping_asks ( played.desk ), "E is in use, so the list asks" );
	report.expect ( !used ( 2 * tick ), "the tick that covers the press leaves it to the list, though it runs a picture later" );
	turn ( true, 3 * tick + 3000000 );
	turn ( false, 3 * tick + 4000000 );
	report.expect ( used ( 3 * tick ), "and the next press is the game's again" );

	input::remapping_cancel ( played.desk );
	input::remapping_wait ( played.desk, slots [ 0 ] );
	turn ( true, 4 * tick + 3000000 );
	report.expect ( !used ( 4 * tick ), "a key that stays down is the list's" );
	turn ( false, 5 * tick + 6000000 );
	input::remapping_listen ( played.desk, held );
	report.expect ( !used ( 5 * tick ), "up to the tick that covers its release" );
	report.expect ( !used ( 6 * tick ), "and is not taken for a press after that" );

	input::remapping_cancel ( played.desk );
	input::remapping_wait ( played.desk, slots [ 0 ] );
	turn ( true, 7 * tick + 3000000 );
	turn ( false, 7 * tick + 4000000 );
	input::remapping_listen ( played.desk, held );
	report.expect ( !used ( 9 * tick ), "nor by the next tick there is, when a slow computer leaves out the one that covers it" );
	turn ( true, 10 * tick + 3000000 );
	report.expect ( used ( 10 * tick ), "which still takes the press after it" );
	play::play_stop ( played );

}

void tests::players_choose_to_hold_or_to_press ( check& report ) {

	const char* letters = "lathe actions 1\naction crouch button 0 way hold\naction fire button 1\nbind crouch key \"C\"\nbind fire key \"F\"\n";
	const char* refused [ 3 ] = { "lathe actions 1\naction walk stick move way press\n", "lathe actions 1\naction crouch button 0 hold 200 way press\n", "lathe actions 1\naction crouch button 0 way sometimes\n" };
	input::action_map map;
	input::action_map later;
	input::action_map scrap;
	input::remap_desk desk;
	input::remap_desk next;
	interface_bench shown;
	stock::lines_writer out;
	stock::text why;

	for ( const char* one : refused )
		report.expect ( !input::maps_read ( one, stock::length ( one ), scrap, why ), why.get ( ) );

	bool fine = input::maps_read ( letters, stock::length ( letters ), map, why );

	if ( !report.expect ( fine, why.get ( ) ) || !report.expect ( interface_bench_start ( shown ), "the pixel font opens" ) )
		return;

	later = map;
	input::remapping_start ( desk, map );
	input::remapping_start ( next, later );
	shown.on.desk = &desk;
	remapping_frame ( shown, -1.0f, -1.0f, false );
	report.expect ( interface_find ( shown.on, gui::node_kind::BUTTON, "Holding" ) && interface_find ( shown.on, gui::node_kind::TEXT, "Works by" ), "crouch can be held or pressed, and the list says which" );

	remapping_click ( shown, "Holding" );
	report.expect ( map.actions [ 0 ].way == input::action_way::PRESS && desk.changed && interface_find ( shown.on, gui::node_kind::BUTTON, "Pressing" ), "a click changes it" );
	input::remapping_way ( desk, 1 );
	report.expect ( map.actions [ 1 ].way == input::action_way::FIXED, "an action the game does not offer it for stays as it is" );

	input::remapping_changes ( desk, out );
	report.expect ( stock::equal ( out.out.get ( ), "lathe actions 1\naction crouch button 0 way press\nbind crouch key \"C\"\n" ), out.out.get ( ) );
	fine = input::remapping_read ( next, out.out.get ( ), out.out.size ( ), why );
	report.expect ( fine && later.actions [ 0 ].way == input::action_way::PRESS, "and the next start of the game has it again" );

	later.actions [ 0 ].way = input::action_way::FIXED;
	fine = input::remapping_read ( next, out.out.get ( ), out.out.size ( ), why );
	report.expect ( fine && later.actions [ 0 ].way == input::action_way::FIXED, "unless the game no longer offers it" );

	remapping_click ( shown, "Reset all" );
	report.expect ( map.actions [ 0 ].way == input::action_way::HOLD, "Reset all brings the game's own way back" );

}

void tests::remapping_tests ( suite& into ) {

	into.add ( "a_pressed_control_takes_the_place_of_another", a_pressed_control_takes_the_place_of_another );
	into.add ( "a_control_in_use_is_swapped_or_left_alone", a_control_in_use_is_swapped_or_left_alone );
	into.add ( "escape_and_the_other_device_stop_the_waiting", escape_and_the_other_device_stop_the_waiting );
	into.add ( "changed_controls_are_kept_as_differences", changed_controls_are_kept_as_differences );
	into.add ( "damaged_controls_files_change_nothing", damaged_controls_files_change_nothing );
	into.add ( "a_key_pressed_for_a_binding_stays_out_of_the_game", a_key_pressed_for_a_binding_stays_out_of_the_game );
	into.add ( "the_controls_list_binds_by_mouse_and_keys", the_controls_list_binds_by_mouse_and_keys );
	into.add ( "players_choose_to_hold_or_to_press", players_choose_to_hold_or_to_press );

}