#include "tests/commanding_tests/commanding_tests.h"
#include "code/build/driver/driver.h"
#include "os/files/folders/folders.h"
#include "os/window/window_events/window_events.h"
#include "program/editing/editing.h"
#include "program/running/running.h"
#include "ship/manifest/manifest.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/fields_tests/fields_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"

const char* tests::commanding_header ( ) {

	return
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"enum class sky : int32_t { CLEAR, RAIN };\n"
		"struct [[lathe::resource]] weather {\n"
		"\t[[lathe::typed, lathe::range ( 0, 20 ), lathe::tip ( \"How hard it blows\" )]] float wind = 2.5f;\n"
		"\t[[lathe::typed]] sky above = sky::CLEAR;\n"
		"\t[[lathe::typed]] lathe::vector3 drift;\n"
		"\tint32_t secret = 7;\n"
		"};\n"
		"struct [[lathe::resource]] yard { int32_t crates = 0; };\n"
		"struct [[lathe::event, lathe::typed ( \"Drops crates into the yard\" )]] drop_crates { int32_t count = 1; float height = 3.0f; };\n"
		"struct [[lathe::event]] quiet { int32_t count = 0; };\n"
		"}\n";

}

const char* tests::commanding_code ( ) {

	return
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void drop ( lathe::events < drop_crates > heard, yard& kept, const weather& now ) {\n"
		"\tfor ( const drop_crates& one : heard )\n"
		"\t\tkept.crates += now.above == sky::RAIN ? one.count * 2 : one.count;\n"
		"}\n"
		"}\n";

}

bool tests::commanding_start ( check& report, const char* name, commanding_bench& out ) {

	world::world authored;
	stock::list < code::module_entry > modules;

	if ( !commanding_module ( report, name, out ) )
		return false;

	world::world_start ( authored );
	modules.push ( out.held.entry );

	bool fine = play::play_start ( out.game, authored, modules );

	return report.expect ( fine, fine ? "the game starts" : out.game.problem.get ( ) );

}

bool tests::commanding_module ( check& report, const char* name, commanding_bench& out ) {

	code::toolset tools;
	code::build_request asked;
	code::build_result made;
	stock::text why;
	stock::writer said;

	if ( !driver_prepare ( name, tools, asked.sdk, out.root ) )
		return false;

	stock::text module = stock::path_join ( out.root, "module" );

	os::folder_create ( module );
	build_write ( module, "game.h", commanding_header ( ) );
	build_write ( module, "game.cpp", commanding_code ( ) );
	asked.name = stock::text ( "game" );
	asked.folder = stock::path_join ( out.root, "objects" );

	bool built = code::build_gather_folder ( module, asked ) && code::build_module ( tools, asked, made );

	code::problems_write ( made.report, said );

	bool loaded = built && code::load_in_place ( made.library, out.held, why );

	return report.expect ( loaded, !built ? said.get ( ) : why.get ( ) );

}

void tests::commanding_stop ( commanding_bench& of ) {

	play::play_stop ( of.game );
	os::folder_remove_tree ( of.root );

}

bool tests::commanding_says ( check& report, commanding_bench& of, const char* line, bool fine, const char* words ) {

	play::typing_answer answer;

	play::typing_run ( of.game, stock::text ( line ), answer );

	return report.expect ( answer.fine == fine && answer.words == words, stock::writer ( ).add ( line ).add ( " -> " ).add ( answer.words ).take ( ).get ( ) );

}

int32_t tests::commanding_crates ( const commanding_bench& of ) {

	const uint8_t* bytes = world::resource_read ( *of.game.in, world::types_find ( of.game.in->types, "game::yard" ) );
	int32_t held = -1;

	if ( bytes )
		stock::bytes_copy ( &held, bytes, 4 );

	return held;

}

void tests::typed_lines_split_into_words ( check& report ) {

	stock::list < play::typing_word > words;
	stock::text why;

	report.expect ( play::typing_split ( stock::text ( "  drop  count=3 place=\"1 2 3\" \"two words\" = 4 " ), words, why ) && words.count ( ) == 5, "a line splits at its spaces" );

	if ( words.count ( ) == 5 ) {

		report.expect ( words [ 0 ].name.empty ( ) && words [ 0 ].value == "drop", "the first word" );
		report.expect ( words [ 1 ].name == "count" && words [ 1 ].value == "3", "a value with its name" );
		report.expect ( words [ 2 ].name == "place" && words [ 2 ].value == "1 2 3", "quotes keep spaces" );
		report.expect ( words [ 3 ].value == "two words" && words [ 4 ].value == "4", "a lone = is left out" );

	}

	report.expect ( !play::typing_split ( stock::text ( "say \"open" ), words, why ) && !why.empty ( ), "an open quote is refused" );
	report.expect ( !play::typing_split ( stock::writer ( ).repeat ( 'a', TYPING_LINE_MOST + 1 ).take ( ), words, why ), "so is a line that is too long" );

}

void tests::typed_settings_are_read_and_set ( check& report ) {

	commanding_bench of;

	if ( !commanding_start ( report, "typed_settings_are_read_and_set", of ) )
		return;

	commanding_says ( report, of, "weather.wind", true, "weather.wind is 2.5" );
	commanding_says ( report, of, "weather.wind 4", true, "weather.wind is 4.0" );
	commanding_says ( report, of, "game::weather.wind = 6.5", true, "weather.wind is 6.5" );
	commanding_says ( report, of, "weather.wind=7", true, "weather.wind is 7.0" );
	commanding_says ( report, of, "weather.wind 44", false, "wind goes from 0.0 to 20.0" );
	commanding_says ( report, of, "weather.wind hard", false, "wind takes a number, not hard" );
	commanding_says ( report, of, "weather.wind", true, "weather.wind is 7.0" );
	commanding_says ( report, of, "weather.above rain", true, "weather.above is RAIN" );
	commanding_says ( report, of, "weather.drift 1,2,3", true, "weather.drift is 1.0 2.0 3.0" );
	commanding_says ( report, of, "weather.drift 1 2", false, "drift takes 3 values with spaces between them, not 2" );
	commanding_says ( report, of, "weather.secret", false, "weather has no setting called secret" );
	commanding_says ( report, of, "yard.crates 5", false, "nothing here is called yard.crates" );
	commanding_says ( report, of, "", false, "type a command or a setting" );

	stock::list < play::typing_entry > found;

	play::typing_entries ( *of.game.in, found );
	report.expect ( found.count ( ) == 4 && found [ 0 ].name == "drop_crates" && found [ 0 ].command && found [ 0 ].tip == "Drops crates into the yard", "every command and setting is listed, by name" );
	play::typing_offers ( *of.game.in, stock::text ( "wi" ), found );
	report.expect ( found.count ( ) == 1 && found [ 0 ].name == "weather.wind" && found [ 0 ].value == "7.0" && found [ 0 ].tip == "How hard it blows", "part of a name finds it, with its value and tip" );
	commanding_stop ( of );

}

void tests::typed_commands_reach_the_next_tick ( check& report ) {

	commanding_bench of;

	if ( !commanding_start ( report, "typed_commands_reach_the_next_tick", of ) )
		return;

	commanding_says ( report, of, "drop_crates count=3", true, "drop_crates sent" );
	commanding_says ( report, of, "drop_crates 2 9.5", true, "drop_crates sent" );
	commanding_says ( report, of, "drop_crates", true, "drop_crates sent" );
	commanding_says ( report, of, "drop_crates 1 2 3", false, "drop_crates takes count, height" );
	commanding_says ( report, of, "drop_crates weight=3", false, "drop_crates has no weight" );
	commanding_says ( report, of, "quiet 3", false, "nothing here is called quiet" );
	play::play_tick ( of.game, nullptr );
	report.same ( commanding_crates ( of ), 6, "the very next tick hears every command" );
	play::play_tick ( of.game, nullptr );
	report.same ( commanding_crates ( of ), 6, "and only once" );
	commanding_stop ( of );

}

void tests::typed_lines_happen_again_after_going_back ( check& report ) {

	commanding_bench of;
	stock::text why;

	if ( !commanding_start ( report, "typed_lines_happen_again_after_going_back", of ) )
		return;

	for ( int32_t i = 0; i < 10; i++ )
		play::play_tick ( of.game, nullptr );

	commanding_says ( report, of, "weather.above RAIN", true, "weather.above is RAIN" );
	commanding_says ( report, of, "drop_crates 2", true, "drop_crates sent" );
	commanding_says ( report, of, "drop_crates 2", true, "drop_crates sent" );
	commanding_says ( report, of, "weather.wind", true, "weather.wind is 2.5" );
	report.expect ( of.game.past.changes.count ( ) == 3, "reading a setting changes nothing" );

	for ( int32_t i = 0; i < 10; i++ )
		play::play_tick ( of.game, nullptr );

	uint64_t after = world::snapshot_hash ( *of.game.in );

	report.same ( commanding_crates ( of ), 8, "two crates twice, doubled by the rain" );

	bool back = play::play_rewind ( of.game, 5, why );

	report.expect ( back, why.get ( ) );
	report.same ( commanding_crates ( of ), 0, "none have fallen yet at tick 5" );
	commanding_says ( report, of, "weather.above", true, "weather.above is CLEAR" );

	bool forward = play::play_rewind ( of.game, 20, why );

	report.expect ( forward, why.get ( ) );
	report.same ( commanding_crates ( of ), 8, "and the same number falls again" );
	report.expect ( world::snapshot_hash ( *of.game.in ) == after, "going forward again types the same lines at the same ticks" );
	commanding_stop ( of );

}

void tests::typed_stands_only_where_it_can ( check& report ) {

	const char* wrong [ 3 ] = {
		"struct [[lathe::component, lathe::typed]] mover { float speed = 1; };",
		"struct [[lathe::component]] mover { [[lathe::typed]] float speed = 1; };",
		"struct [[lathe::event, lathe::typed ( \"one\", \"two\" )]] mover { float speed = 1; };"
	};

	for ( const char* one : wrong )
		report.expect ( generator_refuses ( stock::writer ( ).add ( "#pragma once\n#include \"lathe.h\"\nnamespace game {\n" ).add ( one ).add ( "\n}\n" ).take ( ).get ( ), "#include \"game.h\"\n", "lathe::typed" ), one );

}

void tests::console_types_into_the_game ( check& report ) {

	const char* hint = "Run an action; Tab completes";
	commanding_bench of;
	fields_bench bench;
	stock::list < code::module_entry > modules;

	if ( !commanding_module ( report, "console_types_into_the_game", of ) || !fields_start ( bench, report ) )
		return;

	workshop::shell& made = bench.made;

	modules.push ( of.held.entry );
	made.at->modules = &modules;
	fields_show ( bench, "view_show view=console" );
	fields_type ( bench, hint, "weather.wind 9", gui::field_end::ENTERED );
	report.expect ( made.log.back ( ).find ( "play_type" ) < 0, "with no game playing the line is the editor's own" );
	report.expect ( play::play_start ( made.play, bench.scene.game, modules ), made.play.problem.get ( ) );
	fields_type ( bench, hint, "weather.wind 9", gui::field_end::ENTERED );
	report.expect ( made.log.back ( ).starts ( "play_type" ) && made.log.back ( ).find ( "weather.wind is 9.0" ) > 0, made.log.back ( ).get ( ) );
	made.ui.keys.typed = stock::text ( "drop_crates 2" );
	shell_frame_point ( made, 640.0f, 716.0f, false );
	made.ui.keys.enter = true;
	shell_frame_point ( made, 640.0f, 716.0f, false );
	shell_frame_point ( made, 640.0f, 716.0f, false );
	report.expect ( made.log.back ( ).find ( "drop_crates sent" ) > 0, "the next line can be typed right after Enter, without a click" );

	int32_t steps = bench.scene.doc.steps.count ( );

	fields_type ( bench, hint, "entity_create", gui::field_end::ENTERED );
	report.expect ( made.log.back ( ).starts ( "entity_create" ) && bench.scene.doc.steps.count ( ) >= steps, "the editor's own actions still run" );

	const gui::node* found = shell_hinted ( made, hint );

	if ( !report.expect ( found, "the line is there" ) )
		return;

	gui::node field = *found;

	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, true );
	shell_frame_at ( made, &field, false );

	os::event press = os::event_make ( nullptr, os::event_kind::KEY_DOWN );

	press.pressed = os::key::UP;
	program::editing_key ( made, nullptr, press );
	shell_frame_at ( made, &field, false );
	report.expect ( made.ui.editing == "entity_create", made.ui.editing.get ( ) );
	program::editing_key ( made, nullptr, press );
	shell_frame_at ( made, &field, false );
	report.expect ( made.ui.editing == "drop_crates 2", made.ui.editing.get ( ) );
	press.pressed = os::key::DOWN;
	program::editing_key ( made, nullptr, press );
	shell_frame_at ( made, &field, false );
	program::editing_key ( made, nullptr, press );
	shell_frame_at ( made, &field, false );
	report.expect ( made.ui.editing.empty ( ), "Down goes back to an empty line" );
	made.ui.keys.typed = stock::text ( "wea" );
	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, false );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "weather.wind 9.0   How hard it blows" ), "what can be typed is offered with its value and tip" );
	press.pressed = os::key::TAB;
	program::editing_key ( made, nullptr, press );
	shell_frame_at ( made, &field, false );
	report.expect ( made.ui.editing == "weather.above ", made.ui.editing.get ( ) );
	play::play_stop ( made.play );
	made.at->modules = nullptr;
	os::folder_remove_tree ( of.root );

}

bool tests::commanding_press ( commanding_bench& of, ship::prompting_state& prompt, os::key pressed ) {

	os::event made = os::event_make ( nullptr, os::event_kind::KEY_DOWN );

	made.pressed = pressed;

	return ship::prompting_event ( prompt, of.game, false, made );

}

void tests::console_opens_over_a_shipped_game ( check& report ) {

	commanding_bench of;
	ship::prompting_state prompt;
	ship::game_manifest game;
	ship::game_manifest back;
	stock::lines_writer written;
	stock::text why;
	const char* wrong = "lathe game 1\nscene \"a.scene\"\nmodule \"game.dll\"\nconsole \"Banana\"\n";

	game.scene = stock::text ( "a.scene" );
	game.module = stock::text ( "game.dll" );
	game.console = stock::text ( "`" );
	ship::manifest_write ( game, written );
	report.expect ( ship::manifest_read ( written.out.get ( ), written.out.size ( ), back, why ) && back.console == "`", "the key reads back from the game's file" );
	report.expect ( !ship::manifest_read ( wrong, stock::length ( wrong ), back, why ) && why.starts ( "line 4:" ), "a key that does not exist is refused" );

	if ( !commanding_start ( report, "console_opens_over_a_shipped_game", of ) )
		return;

	ship::prompting_start ( prompt, stock::text ( ) );
	report.expect ( !commanding_press ( of, prompt, os::key::F1 ) && !prompt.open, "a game without a console key has no console" );
	ship::prompting_start ( prompt, stock::text ( "F1" ) );
	report.expect ( !commanding_press ( of, prompt, os::key::W ), "while it is closed the game gets its keys" );
	report.expect ( commanding_press ( of, prompt, os::key::F1 ) && prompt.open, "its key opens it" );
	report.expect ( commanding_press ( of, prompt, os::key::W ), "and then the keys are its own" );

	input::device_frame held;

	held.keys [ static_cast < int32_t > ( os::key::W ) ] = true;
	ship::prompting_hold ( prompt, held );
	report.expect ( !held.keys [ static_cast < int32_t > ( os::key::W ) ], "a held key lets go in the game" );
	ship::prompting_insert ( prompt, "weather.wind 95" );
	commanding_press ( of, prompt, os::key::LEFT );
	commanding_press ( of, prompt, os::key::BACKSPACE );
	report.expect ( prompt.line == "weather.wind 5", prompt.line.get ( ) );
	commanding_press ( of, prompt, os::key::ENTER );
	report.expect ( prompt.line.empty ( ) && prompt.lines.count ( ) == 2 && prompt.lines [ 0 ].typed && prompt.lines [ 1 ].words == "weather.wind is 5.0", prompt.lines.empty ( ) ? "nothing was said" : prompt.lines.back ( ).words.get ( ) );
	ship::prompting_insert ( prompt, "weather.wind 95" );
	commanding_press ( of, prompt, os::key::ENTER );
	report.expect ( prompt.lines.back ( ).wrong, "a refused line is marked" );
	commanding_press ( of, prompt, os::key::UP );
	commanding_press ( of, prompt, os::key::UP );
	report.expect ( prompt.line == "weather.wind 5", prompt.line.get ( ) );
	commanding_press ( of, prompt, os::key::DOWN );
	commanding_press ( of, prompt, os::key::DOWN );
	report.expect ( prompt.line.empty ( ), "Down ends at an empty line" );
	ship::prompting_insert ( prompt, "dro" );
	commanding_press ( of, prompt, os::key::TAB );
	report.expect ( prompt.line == "drop_crates ", prompt.line.get ( ) );
	ship::prompting_insert ( prompt, "3" );
	commanding_press ( of, prompt, os::key::ENTER );
	play::play_tick ( of.game, nullptr );
	report.same ( commanding_crates ( of ), 3, "the next tick hears the command" );
	ship::prompting_insert ( prompt, "\xC3\xA9x" );
	commanding_press ( of, prompt, os::key::LEFT );
	commanding_press ( of, prompt, os::key::BACKSPACE );
	report.expect ( prompt.line == "x" && prompt.caret == 0, "a letter of two bytes goes whole" );
	ship::prompting_write ( prompt, stock::text ( "weather.wind 1" ) );
	ship::prompting_press ( prompt, of.game, true, os::key::ENTER );
	report.expect ( prompt.lines.back ( ).wrong, "with several players a line is refused" );
	commanding_says ( report, of, "weather.wind", true, "weather.wind is 5.0" );
	commanding_press ( of, prompt, os::key::ESCAPE );
	report.expect ( !prompt.open && !commanding_press ( of, prompt, os::key::W ), "Escape gives the keys back" );
	commanding_stop ( of );

}

void tests::console_lines_start_a_game ( check& report ) {

	commanding_bench of;
	const char* given [ 5 ] = { "Kite.exe", "--say", "weather.wind 9", "--say", "drop_crates 4" };
	stock::list < stock::text > arguments;
	stock::writer out;

	if ( !commanding_start ( report, "console_lines_start_a_game", of ) )
		return;

	for ( const char* one : given )
		arguments.push ( stock::text ( one ) );

	bool fine = program::running_say ( of.game, arguments, out );

	report.expect ( fine && stock::text ( out.get ( ), out.size ( ) ) == "weather.wind is 9.0\ndrop_crates sent\n", out.get ( ) );
	play::play_tick ( of.game, nullptr );
	report.same ( commanding_crates ( of ), 4, "the first tick hears what was said" );
	arguments.push ( stock::text ( "--say" ) );
	report.expect ( !program::running_say ( of.game, arguments, out ), "a missing line is refused" );
	commanding_stop ( of );

}

void tests::commanding_tests ( suite& into ) {

	into.add ( "typed_lines_split_into_words", typed_lines_split_into_words );
	into.add ( "typed_settings_are_read_and_set", typed_settings_are_read_and_set );
	into.add ( "typed_commands_reach_the_next_tick", typed_commands_reach_the_next_tick );
	into.add ( "typed_lines_happen_again_after_going_back", typed_lines_happen_again_after_going_back );
	into.add ( "typed_stands_only_where_it_can", typed_stands_only_where_it_can );
	into.add ( "console_types_into_the_game", console_types_into_the_game );
	into.add ( "console_opens_over_a_shipped_game", console_opens_over_a_shipped_game );
	into.add ( "console_lines_start_a_game", console_lines_start_a_game );

}