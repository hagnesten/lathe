#include "tests/telling_tests/telling_tests.h"
#include "code/build/driver/driver.h"
#include "code/loader/load/load.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/logging/logging.h"
#include "play/session/session.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "world/cells/cells.h"

void tests::telling_say ( play::telling_state& into, const world::system_context& from, const char* system, int32_t block, const char* words, const lathe::report_value* given, int32_t count ) {

	code::module_report one;

	one.words = words;
	one.given = given;
	one.count = count;
	one.system = system;
	one.from = &from;
	one.block = block;
	play::telling_hear ( &into, one );

}

void tests::telling_count_aloud ( world::system_context& context ) {

	play::telling_state& into = *static_cast < play::telling_state* > ( context.record->given );
	const lathe::report_value now [ 1 ] = { lathe::report_value ( world::schedule_tick_number ( *context.in ) ) };

	telling_say ( into, context, "count", 0, "at {}", now, 1 );

}

void tests::telling_fills_in_its_values ( check& report ) {

	world::world game;
	stock::writer out;
	lathe::vector3 place;

	world::world_start ( game );
	place.x = 1.5f;
	place.y = -2.0f;

	const lathe::report_value coins [ 2 ] = { lathe::report_value ( 3 ), lathe::report_value ( "ten" ) };

	play::telling_write ( game, "picked up {} of {}", coins, 2, out );
	report.expect ( stock::text ( out.get ( ) ) == "picked up 3 of ten", "each pair of braces takes the next value" );
	out.clear ( );
	play::telling_write ( game, "health", coins, 1, out );
	report.expect ( stock::text ( out.get ( ) ) == "health 3", "a value with no braces follows the words" );
	out.clear ( );
	play::telling_write ( game, "{} and {}", coins, 1, out );
	report.expect ( stock::text ( out.get ( ) ) == "3 and {}", "braces with no value stay as they are" );
	out.clear ( );
	play::telling_write ( game, "{{{}}}", coins, 1, out );
	report.expect ( stock::text ( out.get ( ) ) == "{3}", "doubled braces are written once" );
	out.clear ( );

	const lathe::report_value several [ 5 ] = { lathe::report_value ( true ), lathe::report_value ( 0.1f ), lathe::report_value ( 18446744073709551615ull ), lathe::report_value ( place ), lathe::report_value ( lathe::entity ( ) ) };

	play::telling_write ( game, "{} {} {} {} {}", several, 5, out );
	report.expect ( stock::text ( out.get ( ) ) == "true 0.1 18446744073709551615 (1.500, -2.000, 0.000) no entity", "every kind of value is written as a reader expects it" );
	out.clear ( );

	world::entity door = world::world_create ( game );
	const lathe::report_value unnamed [ 1 ] = { lathe::report_value ( world::cells_entity ( door ) ) };

	play::telling_write ( game, "{}", unnamed, 1, out );
	report.expect ( stock::text ( out.get ( ) ).starts ( "entity " ), "an entity with no name is written by its number" );

}

void tests::telling_reads_the_same_whatever_ran_first ( check& report ) {

	world::world game;
	play::telling_state kept;
	world::system_record record;
	world::system_context first;
	world::system_context second;
	lathe::tick now;

	world::world_start ( game );
	now.number = 1;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &now, sizeof ( lathe::tick ) );
	record.when = world::phase::TICK;
	first.in = &game;
	first.record = &record;
	first.position = 1;
	second = first;
	second.position = 2;
	telling_say ( kept, second, "second", 0, "e", nullptr, 0 );
	telling_say ( kept, first, "first", 2, "d", nullptr, 0 );
	telling_say ( kept, first, "first", 0, "a", nullptr, 0 );
	telling_say ( kept, first, "first", 1, "c", nullptr, 0 );
	telling_say ( kept, first, "first", 0, "b", nullptr, 0 );
	play::telling_ran ( kept, game );

	stock::writer order;

	for ( const play::telling_line& one : kept.lines )
		order.add ( one.words );

	report.expect ( stock::text ( order.get ( ) ) == "abcde", "lines stand by system and block, not by which core was first" );

}

void tests::telling_tells_each_tick_once ( check& report ) {

	world::world authored;
	play::play_state play;
	stock::list < code::module_entry > none;
	world::system_record aloud;
	stock::text why;

	world::world_start ( authored );

	if ( !report.expect ( play::play_start ( play, authored, none ), "the game starts" ) )
		return;

	aloud.name = stock::text ( "count" );
	aloud.run = telling_count_aloud;
	aloud.given = &play.telling;
	world::schedule_add ( play.plan, aloud );

	for ( int32_t i = 0; i < 40; i++ )
		play::play_tick ( play, nullptr );

	report.expect ( play.telling.lines.count ( ) == 40 && play.telling.lines.back ( ).words == "at 40", "every tick is told as it runs" );
	report.expect ( play::play_rewind ( play, 10, why ) && play::play_rewind ( play, 35, why ) && play.telling.lines.count ( ) == 40, "ticks run again on the way to another one are not told again" );
	play::play_tick ( play, nullptr );
	report.expect ( play.telling.lines.count ( ) == 36 && play.telling.lines.back ( ).words == "at 36", "going on from an earlier tick lets go of what came after it, and tells the new ticks" );
	report.expect ( play.telling.lines.back ( ).serial == 41, "with numbers no earlier line had, so a file gets them too" );

}

void tests::telling_leaves_out_what_runs_ahead ( check& report ) {

	world::world game;
	play::telling_state kept;
	world::system_record record;
	world::system_context from;
	lathe::tick now;

	world::world_start ( game );
	now.number = 5;
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), &now, sizeof ( lathe::tick ) );
	record.when = world::phase::TICK;
	from.in = &game;
	from.record = &record;
	kept.quiet = true;
	telling_say ( kept, from, "shoot", 0, "bang", nullptr, 0 );
	kept.quiet = false;
	play::telling_settle ( kept );
	report.same ( kept.lines.count ( ), 0, "a tick answered before its time says nothing" );
	telling_say ( kept, from, "shoot", 0, "bang", nullptr, 0 );
	play::telling_ran ( kept, game );
	telling_say ( kept, from, "shoot", 0, "bang", nullptr, 0 );
	play::telling_settle ( kept );
	report.same ( kept.lines.count ( ), 1, "the tick itself says it once, also when the server has it run again" );
	record.when = world::phase::FRAME;
	telling_say ( kept, from, "draw", 0, "seen", nullptr, 0 );
	play::telling_settle ( kept );
	report.same ( kept.lines.count ( ), 2, "a frame system is always heard" );

}

void tests::telling_lets_go_of_the_oldest_lines ( check& report ) {

	world::world game;
	play::telling_state kept;
	world::system_record record;
	world::system_context from;

	world::world_start ( game );
	record.when = world::phase::FRAME;
	from.in = &game;
	from.record = &record;

	for ( int32_t i = 0; i < TELLING_LINES_MOST + 10; i++ ) {

		const lathe::report_value at [ 1 ] = { lathe::report_value ( i ) };

		telling_say ( kept, from, "loud", 0, "{}", at, 1 );

		if ( i % 1000 == 0 )
			play::telling_settle ( kept );

	}

	play::telling_settle ( kept );
	report.expect ( kept.lines.count ( ) <= TELLING_LINES_MOST && kept.dropped > 0 && kept.lines.count ( ) + kept.dropped == TELLING_LINES_MOST + 10, "a game that says too much keeps a bounded log and counts what it let go of" );
	report.expect ( kept.lines.back ( ).words == stock::writer ( ).number ( TELLING_LINES_MOST + 9 ).take ( ), "and the newest line is still there" );

}

void tests::telling_writes_lines_and_records ( check& report ) {

	play::telling_state kept;
	play::telling_line one;
	stock::writer out;

	one.serial = 1;
	one.tick = 7;
	one.system = stock::text ( "game::doors" );
	one.words = stock::text ( "opened \"north\"" );
	one.level = lathe::report_level::DETAIL;
	kept.lines.push ( one );
	one.serial = 2;
	one.level = lathe::report_level::WARNING;
	kept.lines.push ( one );
	play::logging_since ( kept, 0, lathe::report_level::NOTE, false, out );
	report.expect ( stock::text ( out.get ( ) ) == "tick 7, game::doors, warning: opened \"north\"\n", "a server prints what matters as plain lines" );
	out.clear ( );
	play::logging_since ( kept, 1, lathe::report_level::DETAIL, true, out );
	report.expect ( stock::text ( out.get ( ) ) == "{\"tick\":7,\"level\":\"warning\",\"system\":\"game::doors\",\"words\":\"opened \\\"north\\\"\"}\n", "a file of records holds one JSON object a line, and only those not written yet" );

}

void tests::telling_gathers_checks_of_a_tick ( check& report ) {

	stock::list < play::telling_line > waiting;
	play::telling_line one;

	for ( int32_t i = 0; i < 9; i++ ) {

		one.tick = i < 7 ? 4 : 5;
		one.file = stock::text ( i % 3 == 2 ? "doors.cpp" : "coins.cpp" );
		one.place = i % 3 == 0 ? 0 : 12;
		one.words = stock::writer ( ).add ( "line " ).number ( i ).take ( );
		waiting.push ( one );

	}

	play::telling_gather ( waiting );

	stock::writer said;

	for ( const play::telling_line& left : waiting )
		said.add ( left.words ).letter ( ';' );

	report.expect ( stock::text ( said.get ( ) ) == "line 0;line 1 (2 times in this tick);line 2 (2 times in this tick);line 3;line 6;line 7;line 8;", said.get ( ) );

}

bool tests::telling_file_holds ( const stock::text& path, const stock::text& words ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return true;

	for ( int32_t i = 0; i + words.size ( ) <= bytes.count ( ); i++ )
		if ( stock::bytes_equal ( bytes.data ( ) + i, words.get ( ), words.size ( ) ) )
			return true;

	return false;

}

void tests::checks_in_game_code_name_their_place ( check& report ) {

	code::toolset tools;
	code::build_request asked;
	code::build_result made;
	stock::text root;
	stock::text why;

	if ( !driver_prepare ( "checks_in_game_code_name_their_place", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	build_write ( module, "game.h", "#pragma once\n#include \"lathe.h\"\nnamespace game {\nstruct [[lathe::resource]] purse { int32_t held = 0; int32_t passed = 0; };\n}\n" );
	build_write ( module, "game.cpp", "#include \"game.h\"\nnamespace game {\n[[lathe::system ( tick )]]\nvoid count ( purse& kept, lathe::report log ) {\n\tkept.held++;\n\tfor ( int32_t i = 0; i < 3; i++ )\n\t\tif ( log.check ( kept.held < 3, \"{} is too many\", kept.held ) )\n\t\t\tkept.passed++;\n}\n}\n" );
	asked.name = stock::text ( "game" );
	asked.folder = stock::path_join ( root, "plain" );

	bool built = code::build_gather_folder ( module, asked ) && code::build_module ( tools, asked, made );
	stock::writer said;

	code::problems_write ( made.report, said );

	if ( !report.expect ( built, built ? "a module with a check builds" : said.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	{

		code::loaded_module held;
		world::world authored;
		play::play_state game;
		stock::list < code::module_entry > modules;
		bool loaded = code::load_in_place ( made.library, held, why );

		world::world_start ( authored );

		if ( loaded )
			modules.push ( held.entry );

		if ( report.expect ( loaded && play::play_start ( game, authored, modules ), loaded ? game.problem.get ( ) : why.get ( ) ) ) {

			for ( int32_t i = 0; i < 2; i++ )
				play::play_tick ( game, nullptr );

			report.expect ( game.telling.lines.empty ( ) && game.telling.wrong == 0, "a check that holds says nothing" );
			play::play_tick ( game, nullptr );

			bool told = game.telling.lines.count ( ) == 1;

			report.expect ( told, "one that fails three times in a tick is one line" );

			if ( told ) {

				const play::telling_line& one = game.telling.lines [ 0 ];

				report.expect ( one.level == lathe::report_level::FAULT && one.place == 7 && one.words.ends ( "game.cpp(7): 3 is too many (3 times in this tick)" ), one.words.get ( ) );
				report.expect ( game.telling.wrong == one.serial, "and the log knows of the error" );

			}

		}

		play::play_stop ( game );

	}

	asked.folder = stock::path_join ( root, "shipped" );
	asked.optimize = true;
	asked.debug_info = false;
	report.expect ( code::build_module ( tools, asked, made ), "it builds for shipping" );
	report.expect ( telling_file_holds ( made.library, "game.cpp" ) && !telling_file_holds ( made.library, stock::path_name ( root ) ), "with the file's name and without the folders of this computer" );
	os::folder_remove_tree ( root );

}

void tests::telling_tests ( suite& into ) {

	into.add ( "telling_fills_in_its_values", telling_fills_in_its_values );
	into.add ( "telling_reads_the_same_whatever_ran_first", telling_reads_the_same_whatever_ran_first );
	into.add ( "telling_tells_each_tick_once", telling_tells_each_tick_once );
	into.add ( "telling_leaves_out_what_runs_ahead", telling_leaves_out_what_runs_ahead );
	into.add ( "telling_lets_go_of_the_oldest_lines", telling_lets_go_of_the_oldest_lines );
	into.add ( "telling_writes_lines_and_records", telling_writes_lines_and_records );
	into.add ( "telling_gathers_checks_of_a_tick", telling_gathers_checks_of_a_tick );
	into.add ( "checks_in_game_code_name_their_place", checks_in_game_code_name_their_place );

}