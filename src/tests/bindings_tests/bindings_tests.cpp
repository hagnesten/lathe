#include "tests/bindings_tests/bindings_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "gui/widgets/keys/keys.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::bindings_bench_open ( check& report, mixing_bench& made, const char* actions ) {

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return false;

	if ( actions ) {

		build_write ( made.root, "game.actions", actions );
		made.game.actions = stock::text ( "game.actions" );

	}

	return true;

}

stock::text tests::bindings_file ( const mixing_bench& made ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( made.root, "game.actions" ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::bindings_show ( mixing_bench& made ) {

	gui::pointer_state away;

	workshop::shell_show ( made.made, workshop::dock_view::INPUT );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made.made, 1920.0f, made.high, away );

}

void tests::bindings_press ( mixing_bench& made, const char* key ) {

	made.made.ui.keys.pressed = stock::text ( key );
	mixing_pointer ( made, 0.0f, 0.0f, false );

	for ( int32_t i = 0; i < 2; i++ )
		mixing_pointer ( made, 0.0f, 0.0f, false );

}

void tests::input_actions_edit_the_file_and_undo ( check& report ) {

	mixing_bench made;
	const char* lines [ 18 ] = {
		"input_context_add name=menu",
		"input_context_add name=car above=true",
		"input_action_add name=jump",
		"input_action_add name=walk kind=stick use=move",
		"input_action_add name=brake context=car",
		"input_action_add name=gas kind=axis context=car",
		"input_bind action=jump to=\"key \\\"Space\\\"\"",
		"input_bind action=jump to=\"pad south\"",
		"input_bind action=walk to=\"keys \\\"A\\\" \\\"D\\\" \\\"W\\\" \\\"S\\\"\"",
		"input_bind action=brake to=\"axis left_trigger threshold 0.25\"",
		"input_bind action=jump to=\"key \\\"J\\\" chord key \\\"Left Shift\\\"\" place=0",
		"input_action_set action=brake name=stop hold=250 use=7",
		"input_action_set action=stop tap=120 wait=40 whole=true alone=true",
		"input_context_set context=car name=truck place=1",
		"input_action_set action=jump context=truck",
		"input_unbind action=jump place=1",
		"input_action_remove action=gas",
		"input_context_remove context=truck"
	};
	stock::list < stock::text > files;

	if ( !bindings_bench_open ( report, made, "lathe actions 1\n" ) )
		return;

	for ( const char* line : lines ) {

		int32_t steps = made.bench.doc.at;

		files.push ( bindings_file ( made ) );

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, line );

		report.expect ( done.fine && made.bench.doc.at == steps + 1, stock::writer ( ).add ( line ).add ( ": " ).add ( done.message ).take ( ).get ( ) );

	}

	stock::text moved = files [ 14 ];
	stock::text last = bindings_file ( made );

	report.expect ( files [ 6 ] == "lathe actions 1\ncontext menu\ncontext car above\naction jump button 0\naction walk stick move\naction brake button 1 context car\naction gas axis 0 context car\n", files [ 6 ].get ( ) );
	report.expect ( moved == "lathe actions 1\ncontext truck above\ncontext menu\naction jump button 0\naction walk stick move\naction stop button 7 context truck tap 120 whole alone wait 40\naction gas axis 0 context truck\nbind jump key \"J\" chord key \"Left Shift\"\nbind jump pad south\nbind walk keys \"A\" \"D\" \"W\" \"S\"\nbind stop axis left_trigger threshold 0.25\n", moved.get ( ) );
	report.expect ( last == "lathe actions 1\ncontext menu\naction jump button 0\naction walk stick move\naction stop button 7 tap 120 whole alone wait 40\nbind jump key \"J\" chord key \"Left Shift\"\nbind walk keys \"A\" \"D\" \"W\" \"S\"\nbind stop axis left_trigger threshold 0.25\n", last.get ( ) );

	for ( int32_t i = files.count ( ) - 1; i >= 0; i-- ) {

		workshop::actions_command ( made.registry, made.at, "edit_undo" );
		report.expect ( bindings_file ( made ) == files [ i ], stock::writer ( ).add ( "undo takes back " ).add ( lines [ i ] ).take ( ).get ( ) );

	}

	for ( int32_t i = 0; i < files.count ( ); i++ )
		workshop::actions_command ( made.registry, made.at, "edit_redo" );

	report.expect ( bindings_file ( made ) == last, "and redo brings all of it back" );
	mixing_bench_close ( made );

}

void tests::input_actions_refuse_what_would_break_it ( check& report ) {

	mixing_bench made;
	const char* wrong [ 17 ] [ 2 ] = {
		{ "input_context_add name=car", "there is already a context named car" },
		{ "input_context_add name=\"two words\"", "a context's name is letters, digits and _ . - / :, starting with a letter or _" },
		{ "input_context_set context=game above=true", "the context game is always there, first and under the others" },
		{ "input_context_remove context=boat", "there is no context named boat" },
		{ "input_action_add name=jump", "there is already an action named jump" },
		{ "input_action_add name=9lives", "an action's name is letters, digits and _ . - / :, starting with a letter or _" },
		{ "input_action_add name=fly use=32", "a button is read as 0 to 31 or none" },
		{ "input_action_add name=fly kind=axis use=4", "an axis is read as 0 to 3 or none" },
		{ "input_action_set action=walk use=jump", "a stick is read as move, look or none" },
		{ "input_action_set action=walk hold=200", "only a button takes hold or tap" },
		{ "input_action_set action=jump hold=200 tap=100", "an action takes hold or tap, not both" },
		{ "input_action_set action=jump name=walk", "there is already an action named walk" },
		{ "input_bind action=jump to=\"key \\\"Sideways\\\"\"", "there is no key named \"Sideways\"" },
		{ "input_bind action=jump to=\"pad south\nbind walk motion\"", "a binding is one line" },
		{ "input_bind action=walk to=\"motion\"", "motion, gyro and drag turn a stick marked look" },
		{ "input_bind action=jump to=\"pad south\" place=1", "jump has 1 bindings, counted from 0" },
		{ "input_unbind action=walk place=0", "walk has 0 bindings, counted from 0" }
	};

	if ( !bindings_bench_open ( report, made, "lathe actions 1\ncontext car\naction jump button 0\naction walk stick move\nbind jump key \"Space\"\n" ) )
		return;

	stock::text before = bindings_file ( made );

	for ( const auto& each : wrong ) {

		workshop::action_result done = workshop::actions_command ( made.registry, made.at, each [ 0 ] );

		report.expect ( !done.fine && done.message == each [ 1 ], stock::writer ( ).add ( each [ 0 ] ).add ( ": " ).add ( done.message ).take ( ).get ( ) );

	}

	report.expect ( bindings_file ( made ) == before && made.bench.doc.at == 0, "nothing refused reaches the file or the history" );
	mixing_bench_close ( made );

}

void tests::the_input_view_makes_a_file_and_binds_keys ( check& report ) {

	mixing_bench made;
	workshop::project read;
	stock::text why;

	if ( !bindings_bench_open ( report, made, nullptr ) )
		return;

	bindings_show ( made );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Create action file" ) );
	report.expect ( workshop::project_open ( made.game.file, read, why ) && read.actions == "game.actions" && bindings_file ( made ) == "lathe actions 1\n", "the view's button makes the file and names it in the project" );
	made.game = read;
	workshop::actions_command ( made.registry, made.at, "input_action_add name=jump" );
	bindings_show ( made );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::SELECTABLE, "jump" ) );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::BUTTON, "Add binding" ) );
	report.expect ( bindings_file ( made ) == "lathe actions 1\naction jump button 0\nbind jump key \"None\"\n", bindings_file ( made ).get ( ) );

	auto wait = [ & ] ( const char* shown ) {

		const gui::node* field = nullptr;

		for ( const gui::node& one : made.made.ui.nodes )
			if ( one.kind == gui::node_kind::FIELD && one.hint == "Click and press a key" && one.words == shown )
				field = &one;

		mixing_click ( made, field );

		return shell_node ( made.made, gui::node_kind::FIELD, KEYS_WAITING_ONE ) != nullptr;

	};

	report.expect ( wait ( "" ), "a click on the empty key field makes it wait for a key" );
	bindings_press ( made, "Left Shift" );
	report.expect ( bindings_file ( made ).find ( "bind jump key \"Left Shift\"\n" ) >= 0, "a key such as Shift is taken alone" );
	report.expect ( wait ( "Left Shift" ), "another click waits again" );
	mixing_pointer ( made, 1.0f, made.high - 1.0f, true );
	mixing_pointer ( made, 1.0f, made.high - 1.0f, false );
	bindings_press ( made, "K" );
	report.expect ( bindings_file ( made ).find ( "bind jump key \"Left Shift\"\n" ) >= 0, "a click somewhere else keeps the key it had" );
	report.expect ( wait ( "Left Shift" ), "and a third click" );
	bindings_press ( made, "Escape" );
	report.expect ( bindings_file ( made ).find ( "bind jump key \"Escape\"\n" ) >= 0, "takes Escape, which a game's menu needs" );
	mixing_bench_close ( made );

}

void tests::the_input_view_shows_what_is_held_while_playing ( check& report ) {

	mixing_bench made;
	const char* words = "lathe actions 1\naction jump button 0\naction gas axis 0\nbind jump key \"Space\"\nbind gas pair \"A\" \"D\"\n";

	if ( !bindings_bench_open ( report, made, words ) )
		return;

	bindings_show ( made );
	report.expect ( shell_node ( made.made, gui::node_kind::TEXT, "Space" ) != nullptr, "while the game is stopped the list says what is bound" );
	workshop::shell_act ( made.made, "play_start paused=true" );
	bindings_show ( made );

	input::device_frame held;

	held.keys [ static_cast < int32_t > ( os::key::SPACE ) ] = true;
	held.keys [ static_cast < int32_t > ( os::key::D ) ] = true;
	report.expect ( made.made.play.playing && play::play_tick ( made.made.play, &held ), "the game plays a tick with Space and D down" );
	bindings_show ( made );
	report.expect ( shell_node ( made.made, gui::node_kind::TEXT, "held" ) && shell_node ( made.made, gui::node_kind::TEXT, "1.00" ), "and the list says jump is held and gas is at 1" );
	workshop::shell_act ( made.made, "input_action_add name=dash" );
	report.expect ( made.made.status_wrong && bindings_file ( made ) == words, "the file is not changed while the game plays" );
	workshop::shell_act ( made.made, "play_stop" );
	build_write ( made.root, "game.actions", "lathe actions 1\naction jump button nine\n" );
	workshop::shell_act ( made.made, "play_start" );
	report.expect ( !made.made.play.playing && made.made.status.find ( "game.actions, line 2" ) >= 0, made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::the_input_view_shows_every_device ( check& report ) {

	mixing_bench made;
	os::pad_report one;

	if ( !bindings_bench_open ( report, made, "lathe actions 1\nplayers 2\naction jump button 0\nbind jump pad south\n" ) )
		return;

	bindings_show ( made );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::SELECTABLE, "Devices" ) );
	report.expect ( made.made.sensing.on && shell_node ( made.made, gui::node_kind::TEXT, "No pad is connected" ) && shell_node ( made.made, gui::node_kind::TEXT, "Press a key or move a stick" ), "the page asks for the devices and says when there is nothing to show" );

	workshop::sensing_sheet& sheet = made.made.sensing;
	os::event got;

	got.kind = os::event_kind::KEY_DOWN;
	got.pressed = os::key::W;
	got.time = 1000000000ll;
	input::stamps_note ( sheet.seen.changes, got );
	sheet.seen.keys [ static_cast < int32_t > ( os::key::W ) ] = true;
	one.seat = 1;
	one.connected = true;
	one.family = os::pad_family::DUALSENSE;
	one.state.battery = 0.5f;
	os::pad_press ( one.state, os::pad_button::SOUTH, true );
	input::devices_pad_reported ( one, 1500000000ll, sheet.seen );

	for ( int64_t i = 1; i <= 10; i++ ) {

		os::pad_move ( one.state, os::pad_axis::LEFT_X, static_cast < float > ( i ) * 0.05f );
		input::devices_pad_reported ( one, 1500000000ll + i * 8000000ll, sheet.seen );

	}

	workshop::sensing_take ( sheet, 2000000000ll );
	report.expect ( sheet.recent.count ( ) == 3 && sheet.seen.changes.count == 0, "a stick on its way is one change" );
	bindings_show ( made );
	report.expect ( shell_node ( made.made, gui::node_kind::TEXT, "Pad 2, DualSense, battery 50%" ) && shell_node ( made.made, gui::node_kind::TEXT, "south" ), "a pad is named with its battery and what it holds" );
	report.expect ( shell_node ( made.made, gui::node_kind::TEXT, "Pad 2, left_x to 0.50" ) && shell_node ( made.made, gui::node_kind::TEXT, "0.42 s ago" ) && shell_node ( made.made, gui::node_kind::TEXT, "W down" ) && shell_node ( made.made, gui::node_kind::TEXT, "1.00 s ago" ), "the latest changes say what moved and when" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::SELECTABLE, "jump" ) );
	report.expect ( shell_node ( made.made, gui::node_kind::BUTTON, "Add binding" ) != nullptr, "picking an action leaves the page" );
	workshop::shell_act ( made.made, "input_players count=4" );
	report.expect ( bindings_file ( made ).starts ( "lathe actions 1\nplayers 4\naction jump" ), bindings_file ( made ).get ( ) );
	mixing_bench_close ( made );

}

void tests::bindings_tests ( suite& into ) {
	into.add ( "input_actions_edit_the_file_and_undo", input_actions_edit_the_file_and_undo );
	into.add ( "input_actions_refuse_what_would_break_it", input_actions_refuse_what_would_break_it );
	into.add ( "the_input_view_makes_a_file_and_binds_keys", the_input_view_makes_a_file_and_binds_keys );
	into.add ( "the_input_view_shows_every_device", the_input_view_shows_every_device );
	into.add ( "the_input_view_shows_what_is_held_while_playing", the_input_view_shows_what_is_held_while_playing );

}