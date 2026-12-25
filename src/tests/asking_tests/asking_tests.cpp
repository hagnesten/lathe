#include "tests/asking_tests/asking_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/flaws_tests/flaws_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/needs_tests/needs_tests.h"
#include "code/loader/making/making.h"
#include "code/reflect/emit/emit.h"
#include "content/checking/checking.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"
#include "ship/bundle/bundle.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::asking_costs ( const lathe::import_source& from, lathe::check_notes& notes ) {

	int32_t line = 1;

	for ( int64_t i = 0; i < from.size; i++ ) {

		if ( from.bytes [ i ] == '-' )
			notes.say ( "a cost is below zero", line );

		line += from.bytes [ i ] == '\n' ? 1 : 0;

	}

}

void tests::asking_names ( const lathe::import_source& from, lathe::check_notes& notes ) {

	notes.say ( from.name );

}

content::asked_check tests::asking_sample ( const char* ending, uint64_t stamp, void ( *run ) ( const lathe::import_source&, lathe::check_notes& ), const void* owner ) {

	content::asked_check made;

	made.ending = stock::text ( ending );
	made.stamp = stamp;
	made.make = code::making_check;
	made.run = reinterpret_cast < void* > ( run );
	made.owner = owner;

	return made;

}

void tests::game_checks_are_read_from_code ( check& report ) {

	const char* takes = " void a ( const lathe::import_source& from, lathe::check_notes& notes ) { }";
	code::model made;
	code::problems problems;
	stock::writer out;
	stock::writer said;

	bool read = generator_build ( "", "namespace game {\n[[lathe::check ( \"csv\", \"scene\", version ( 3 ) )]]\nvoid costs ( const lathe::import_source& from, lathe::check_notes& notes ) { }\n}\n", made, problems );

	code::problems_write ( problems, said );

	if ( !report.expect ( read && made.checks.count ( ) == 1, read ? "a check is read" : said.get ( ) ) )
		return;

	report.expect ( made.checks [ 0 ].endings.count ( ) == 2 && made.checks [ 0 ].version == "3", "with its endings and its version" );
	code::emit_module ( made, out );

	stock::text text ( out.get ( ), out.size ( ) );

	report.expect ( text.find ( "info.run = ::game::costs;" ) > 0 && text.find ( "info.ending = \"scene\";" ) > 0 && text.find ( "calls->check_add ( into, &info )" ) > 0, "the generated code registers it for both" );

	const char* const refused [ 4 ] [ 2 ] = {
		{ "[[lathe::check]]", "needs the ending of the files it looks at" },
		{ "[[lathe::check ( \".csv\" )]]", "without its dot" },
		{ "[[lathe::check ( \"data/csv\" )]]", "cannot be the ending" },
		{ "[[lathe::check ( \"csv\", version ( 1.5 ) )]]", "takes a whole number as its version" }
	};

	for ( const char* const* one : refused )
		report.expect ( generator_refuses ( "", stock::writer ( ).add ( one [ 0 ] ).add ( takes ).get ( ), one [ 1 ] ), one [ 0 ] );

	report.expect ( generator_refuses ( "", "[[lathe::check ( \"csv\" )]] void a ( lathe::check_notes& notes ) { }", "so it takes const lathe::import_source&" ), "a function that takes something else is refused" );

}

void tests::game_checks_say_what_is_wrong ( check& report ) {

	needs_bench bench;
	content::asset_links links;
	content::check_levels levels;
	content::check_memory memory;
	stock::list < content::check_finding > found;
	int32_t owner = 0;

	if ( !needs_make ( bench, report ) )
		return;

	build_write ( bench.game, "data/prices.asked", "sword 5\nshield -2\nbow -1\n" );
	content::asking_add ( asking_sample ( "asked", 1, asking_costs, &owner ) );
	content::asking_add ( asking_sample ( "ASKED", 2, asking_names, &owner ) );
	report.expect ( content::links_scan ( links, bench.game ), "the game's folder is read" );
	content::checking_run ( links, levels, memory, found );
	report.same ( flaws_count ( found, content::check_rule::OWN ), 3, "every check for an ending looks at its files" );
	report.expect ( flaws_has ( found, content::check_rule::OWN, "data/prices.asked", "line 2: a cost is below zero" ) && flaws_has ( found, content::check_rule::OWN, "data/prices.asked", "line 3: a cost is below zero" ), "and says what is wrong on which line" );
	report.expect ( flaws_has ( found, content::check_rule::OWN, "data/prices.asked", "data/prices.asked" ), "it knows the file by its path in the game" );

	for ( const content::check_finding& one : found )
		if ( one.rule == content::check_rule::OWN && one.words.starts ( "line 2" ) )
			report.expect ( content::checking_line ( one, stock::text ( "data/prices.asked" ) ) == "data/prices.asked: line 2: a cost is below zero", content::checking_line ( one, stock::text ( "data/prices.asked" ) ).get ( ) );

	levels.of [ static_cast < int32_t > ( content::check_rule::OWN ) ] = content::check_level::OFF;
	content::checking_run ( links, levels, memory, found );
	report.same ( flaws_count ( found, content::check_rule::OWN ), 0, "turned off they say nothing" );
	content::asking_drop ( &owner );
	report.expect ( content::asking_stamp ( stock::text ( "data/prices.asked" ) ) == 0, "and they leave with the code" );

}

void tests::game_checks_look_again_only_after_a_change ( check& report ) {

	needs_bench bench;
	content::asset_links links;
	content::check_levels levels;
	content::check_memory memory;
	stock::list < content::check_finding > found;
	int32_t owner = 0;
	int32_t newer = 0;

	if ( !needs_make ( bench, report ) )
		return;

	build_write ( bench.game, "data/one.asked", "sword -5\n" );
	build_write ( bench.game, "data/two.asked", "sword 5\n" );
	content::asking_add ( asking_sample ( "asked", 1, asking_costs, &owner ) );
	content::links_scan ( links, bench.game );
	content::checking_run ( links, levels, memory, found );
	report.same ( memory.asked, 2, "the first look asks about both files" );
	content::checking_run ( links, levels, memory, found );
	report.expect ( memory.asked == 0 && flaws_count ( found, content::check_rule::OWN ) == 1, "the next asks about none and still says what was wrong" );

	build_write ( bench.game, "data/two.asked", "sword 5\nbow -1\n" );
	content::links_scan ( links, bench.game );
	content::checking_run ( links, levels, memory, found );
	report.expect ( memory.asked == 1 && flaws_count ( found, content::check_rule::OWN ) == 2, "a file that changed is looked at again" );

	content::asking_add ( asking_sample ( "asked", 2, asking_names, &newer ) );
	content::asking_drop ( &owner );
	content::checking_run ( links, levels, memory, found );
	report.expect ( memory.asked == 2 && flaws_has ( found, content::check_rule::OWN, "data/one.asked", "data/one.asked" ), "and so is every file when the check itself changed" );
	content::asking_drop ( &newer );

}

void tests::game_checks_stop_a_ship ( check& report ) {

	code::toolset tools;
	ship::ship_request asked;
	ship::ship_result made;
	stock::writer said;
	stock::text root;

	if ( !driver_prepare ( "game_checks_stop_a_ship", tools, asked.sdk, root ) )
		return;

	stock::text module = stock::path_join ( root, "module" );

	os::folder_create ( module );
	os::folder_create ( stock::path_join ( root, "data" ) );
	build_write ( module, "game.h",
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::row ( \"data/shop.csv\" )]] price { int32_t cost = 0; };\n"
		"}\n" );
	build_write ( module, "game.cpp",
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::check ( \"csv\" )]]\n"
		"void costs ( const lathe::import_source& from, lathe::check_notes& notes ) {\n"
		"\tint32_t line = 1;\n"
		"\tfor ( int64_t i = 0; i < from.size; i++ ) {\n"
		"\t\tif ( from.bytes [ i ] == '-' )\n"
		"\t\t\tnotes.say ( \"a cost is below zero\", line );\n"
		"\t\tline += from.bytes [ i ] == '\\n' ? 1 : 0;\n"
		"\t}\n"
		"}\n"
		"}\n" );
	build_write ( root, "level.scene", "lathe scene 1\n@7 entity\n" );
	build_write ( root, "data/shop.csv", "name,cost\nsword,5\nshield,-2\n" );

	os::program_path ( asked.program );
	asked.name = stock::text ( "Shop" );
	asked.scene = stock::path_join ( root, "level.scene" );
	asked.module = module;
	asked.content = root;
	asked.out = stock::path_join ( root, "Shop" );
	asked.build = stock::path_join ( root, "objects" );
	asked.checks.of [ static_cast < int32_t > ( content::check_rule::OWN ) ] = content::check_level::STOP;

	bool shipped = ship::ship_make ( asked, tools, made );

	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );
	report.expect ( !shipped && made.problem.find ( "data/shop.csv: line 3: a cost is below zero" ) > 0, said.get ( ) );

	build_write ( root, "data/shop.csv", "name,cost\nsword,5\nshield,2\n" );
	shipped = ship::ship_make ( asked, tools, made );
	said = stock::writer ( );
	code::problems_write ( made.report, said.add ( made.problem ).letter ( ' ' ) );
	report.expect ( shipped, said.get ( ) );
	report.expect ( content::asking_stamp ( stock::text ( "shop.csv" ) ) == 0, "a ship leaves no check behind" );
	os::folder_remove_tree ( root );

}

void tests::asking_tests ( suite& into ) {

	into.add ( "game_checks_are_read_from_code", game_checks_are_read_from_code );
	into.add ( "game_checks_say_what_is_wrong", game_checks_say_what_is_wrong );
	into.add ( "game_checks_look_again_only_after_a_change", game_checks_look_again_only_after_a_change );
	into.add ( "game_checks_stop_a_ship", game_checks_stop_a_ship );

}