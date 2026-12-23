#include "tests/keyed_tests/keyed_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/kept_tests/kept_tests.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "world/snapshots/snapshots.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::keyed_reads ( check& report, world::world& in, const char* lines, const char* wanted, const char* why ) {

	world::world fresh;
	world::world again;
	world::scene_set set;
	world::scene_set second;
	stock::text said;

	world::world_start ( fresh );
	world::world_start ( again );
	fresh.types = in.types;
	again.types = in.types;
	world::scenes_start ( set, 1 );
	world::scenes_start ( second, 1 );

	uint32_t level = world::scenes_load ( fresh, set, "level", lines, stock::length ( lines ), said );

	if ( why )
		return report.expect ( level == SCENE_NONE && said.find ( why ) >= 0, stock::writer ( ).add ( "wanted: " ).add ( why ).add ( ", said: " ).add ( said ).get ( ) );

	if ( !report.expect ( level != SCENE_NONE, said.get ( ) ) )
		return false;

	stock::text words = kept_words ( fresh, level );
	uint32_t copied = world::scenes_load ( again, second, "level", words.get ( ), words.size ( ), said );

	return report.expect ( words == wanted, words.get ( ) ) && report.expect ( copied != SCENE_NONE && kept_words ( again, copied ) == words, "a saved scene opens again and is written the same" );

}

void tests::keyed_scene ( check& report, world::world& in ) {

	const char* full = "lathe scene 1\n@4 entity\n@4 game::shop.prices 0 5\n@4 game::shop.prices 1 -7\n@4 game::shop.reach -3 0.5\n@4 game::shop.reach 12 2.0\n@4 game::shop.debts @4 1\n@4 game::shop.debts @5 9\n@4 game::shop.debts @6 2\n@5 entity\n@6 entity\n";
	const char* empty = "lathe scene 1\n@4 entity\n@4 game::shop.prices\n@4 game::shop.reach\n@4 game::shop.debts\n";
	const char* mixed = "lathe scene 1\n@4 entity\n@4 game::shop.reach 9 1.0\n@4 game::shop.prices 1 6\n@4 game::shop.reach -2 3.0 4 2.0\n@4 game::shop.prices 0 5\n";
	const char* sorted = "lathe scene 1\n@4 entity\n@4 game::shop.prices 0 5\n@4 game::shop.prices 1 6\n@4 game::shop.reach -2 3.0\n@4 game::shop.reach 4 2.0\n@4 game::shop.reach 9 1.0\n@4 game::shop.debts\n";

	keyed_reads ( report, in, full, full, nullptr );
	keyed_reads ( report, in, empty, empty, nullptr );
	keyed_reads ( report, in, mixed, sorted, nullptr );
	keyed_reads ( report, in, "lathe scene 1\nshape game::offer 1 cost 1\n@4 entity\n@4 game::shelf.offers 8 70\n@4 game::shelf.offers 3 20\n", "lathe scene 1\nshape game::offer 1 cost 1 off 1\n@4 entity\n@4 game::shelf.offers 3 20 0.25\n@4 game::shelf.offers 8 70 0.25\n", nullptr );
	keyed_reads ( report, in, "lathe scene 1\n@4 entity\n@4 game::shop.prices 1 5\n@4 game::shop.reach 1 1.0\n@4 game::shop.prices 1 6\n", nullptr, "line 5: the map game::shop.prices of @4 has a key twice" );
	keyed_reads ( report, in, "lathe scene 1\n@4 entity\n@4 game::shop.debts @5 1\n@4 game::shop.debts @5 2\n@5 entity\n", nullptr, "line 4: the map game::shop.debts of @4 has a key twice" );

	const char* change = "@4 game::shop.reach 7 7.0\n";
	const char* twice = "@4 game::shop.reach 7 7.0\n@4 game::shop.reach 7 8.0\n";
	world::world other;
	world::scene_set set;
	stock::text why;

	world::world_start ( other );
	other.types = in.types;
	world::scenes_start ( set, 1 );

	uint32_t level = world::scenes_load ( other, set, "level", mixed, stock::length ( mixed ), why );

	if ( !report.expect ( level != SCENE_NONE, why.get ( ) ) )
		return;

	report.expect ( world::scene_apply ( other, level, change, stock::length ( change ), why ), why.get ( ) );
	report.expect ( kept_words ( other, level ) == "lathe scene 1\n@4 entity\n@4 game::shop.prices 0 5\n@4 game::shop.prices 1 6\n@4 game::shop.reach 7 7.0\n@4 game::shop.debts\n", "applying lines of one map replaces that map alone, so undo brings back what was there" );
	report.expect ( !world::scene_apply ( other, level, twice, stock::length ( twice ), why ) && why.find ( "has a key twice" ) >= 0, "a change that brings a key twice is refused" );

}
void tests::keyed_maps_are_changed_by_a_game ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "keyed_maps_are_changed_by_a_game", tools, sdk, root ) )
		return;

	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"enum class item { SWORD, BOW, SHIELD };\n"
		"struct [[lathe::component]] shop { lathe::map < item, int32_t > prices; lathe::map < int32_t, float > reach; lathe::map < lathe::entity, int32_t > debts; };\n"
		"struct [[lathe::value]] offer { int32_t cost = 1; float off = 0.25f; };\n"
		"struct [[lathe::component]] shelf { lathe::map < int32_t, offer > offers; };\n"
		"struct [[lathe::resource]] tally { int32_t count = 0; int32_t sword = 0; int32_t bow = 0; int32_t order = 0; int32_t known = 0; int32_t refused = 0; float far = 0; int32_t owed = 0; };\n"
		"}\n";
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void trade ( lathe::query < lathe::entity, shop& > all, lathe::kept kept, const lathe::tick& now, lathe::commands make ) {\n"
		"\tif ( now.number == 1 )\n"
		"\t\tmake.create < shop > ( );\n"
		"\tfor ( auto [ who, one ] : all ) {\n"
		"\t\tif ( now.number == 2 ) {\n"
		"\t\t\tkept.set ( one.prices, item::BOW, 30 );\n"
		"\t\t\tkept.set ( one.prices, item::SWORD, 20 );\n"
		"\t\t\tkept.set ( one.prices, item::BOW, 35 );\n"
		"\t\t\tfor ( int32_t i = 0; i < 100; i++ )\n"
		"\t\t\t\tkept.set ( one.reach, i * 37 % 100 - 50, i * 37 % 100 );\n"
		"\t\t\tkept.set ( one.debts, who, 12 );\n"
		"\t\t}\n"
		"\t\tif ( now.number == 3 ) {\n"
		"\t\t\tkept.remove ( one.prices, item::SWORD );\n"
		"\t\t\tkept.remove ( one.prices, item::SHIELD );\n"
		"\t\t\tkept.clear ( one.debts );\n"
		"\t\t}\n"
		"\t}\n"
		"}\n"
		"[[lathe::system ( tick, after ( trade ) )]]\n"
		"void look ( lathe::query < lathe::entity, const shop& > all, lathe::kept kept, tally& total ) {\n"
		"\tfor ( auto [ who, one ] : all ) {\n"
		"\t\tconst int32_t* sword = kept.find ( one.prices, item::SWORD );\n"
		"\t\tconst int32_t* bow = kept.find ( one.prices, item::BOW );\n"
		"\t\tconst int32_t* owed = kept.find ( one.debts, who );\n"
		"\t\tconst float* far = kept.find ( one.reach, -50 );\n"
		"\t\ttotal.count = kept.count ( one.prices );\n"
		"\t\ttotal.sword = sword ? *sword : -1;\n"
		"\t\ttotal.bow = bow ? *bow : -1;\n"
		"\t\ttotal.owed = owed ? *owed : -1;\n"
		"\t\ttotal.far = far ? *far : -1.0f;\n"
		"\t\ttotal.order = 0;\n"
		"\t\ttotal.known = 0;\n"
		"\t\tint32_t last = -1000;\n"
		"\t\tfor ( const auto& each : kept.items ( one.reach ) ) {\n"
		"\t\t\ttotal.order += each.key > last && each.value == each.key + 50 ? 1 : 0;\n"
		"\t\t\ttotal.known += kept.has ( one.reach, each.key ) ? 1 : 0;\n"
		"\t\t\tlast = each.key;\n"
		"\t\t}\n"
		"\t\tlathe::map < item, int32_t > other;\n"
		"\t\ttotal.refused += kept.set ( other, item::BOW, 1 ) ? 0 : 1;\n"
		"\t}\n"
		"}\n"
		"}\n";
	code::loaded_module loaded;
	code::build_request asked;
	code::build_result made;
	stock::writer said;
	stock::text why;

	build_write ( root, "game/game.h", header );
	build_write ( root, "game/game.cpp", code );
	asked.name = stock::text ( "game" );
	asked.sources.push ( stock::path_join ( root, "game/game.h" ) );
	asked.sources.push ( stock::path_join ( root, "game/game.cpp" ) );
	asked.folder = stock::path_join ( root, "out" );
	asked.sdk = sdk;

	bool built = code::build_module ( tools, asked, made );

	code::problems_write ( made.report, said );

	if ( report.expect ( built && code::load_module ( made.library, 1, loaded, why ), built ? why.get ( ) : said.get ( ) ) ) {

		world::world game;
		world::schedule plan;
		code::module_host host;

		world::world_start ( game );
		code::module_host_start ( host, game, plan );

		if ( report.expect ( code::module_register ( host, loaded.entry, why ) && world::schedule_build ( plan ), why.get ( ) ) ) {

			int32_t type = world::types_find ( game.types, "game::tally" );
			keyed_tally seen;

			driver_step ( game, plan, 1 );
			driver_step ( game, plan, 2 );
			world::cells_resource ( game, type, seen );
			report.expect ( seen.count == 2 && seen.sword == 20 && seen.bow == 35 && seen.owed == 12, "a key set twice keeps its last value" );
			report.expect ( seen.order == 100 && seen.known == 100 && seen.far == 0.0f, "a hundred keys set out of order are walked in order and all found" );
			driver_step ( game, plan, 3 );
			world::cells_resource ( game, type, seen );
			report.expect ( seen.count == 1 && seen.sword == -1 && seen.bow == 35 && seen.owed == -1, "a removed key is gone and the others stay" );
			report.expect ( seen.refused == 2, "a system that only reads cannot set a key" );
			keyed_scene ( report, game );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::keyed_maps_with_wrong_keys_are_refused ( check& report ) {

	report.expect ( generator_refuses ( "struct [[lathe::component]] m { lathe::map < float, int > x; };", "", "key is not a whole number" ), "a decimal number as a key" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] m { lathe::map < lathe::text, int > x; };", "", "a key the generator cannot use: lathe::text" ), "text as a key" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] m { lathe::map < int, lathe::text > x; };", "", "a type the generator does not know" ), "text as a value" );
	report.expect ( generator_refuses ( "struct [[lathe::value]] inner { lathe::text name; }; struct [[lathe::component]] m { lathe::map < int, inner > x; };", "", "a map to values that keep text or lists" ), "a value with text further in" );
	report.expect ( generator_refuses ( "struct [[lathe::component]] m { lathe::buffer < lathe::map < int, int > > x; };", "", "a list holds plain data" ), "a list of maps" );

}

void tests::keyed_tests ( suite& into ) {

	into.add ( "keyed_maps_are_changed_by_a_game", keyed_maps_are_changed_by_a_game );
	into.add ( "keyed_maps_with_wrong_keys_are_refused", keyed_maps_with_wrong_keys_are_refused );

}