#include "tests/kept_tests/kept_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::kept_text_and_lists_are_changed_by_a_game ( check& report ) {

	code::toolset tools;
	stock::text sdk;
	stock::text root;

	if ( !driver_prepare ( "kept_text_and_lists_are_changed_by_a_game", tools, sdk, root ) )
		return;

	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct mark { int32_t worth = 0; float x = 0; };\n"
		"struct [[lathe::component]] sign { lathe::text words; lathe::buffer < mark > marks; };\n"
		"struct [[lathe::resource]] tally { int32_t letters = 0; int32_t first = 0; int32_t marks = 0; int32_t sum = 0; int32_t last = 0; int32_t refused = 0; };\n"
		"}\n";
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void paint ( lathe::query < lathe::entity, sign& > all, lathe::kept kept, const lathe::tick& now, lathe::commands make ) {\n"
		"\tif ( now.number == 1 )\n"
		"\t\tmake.create < sign > ( );\n"
		"\tfor ( auto [ who, one ] : all ) {\n"
		"\t\tif ( now.number == 2 ) {\n"
		"\t\t\tkept.write ( one.words, \"Open\" );\n"
		"\t\t\tfor ( int32_t i = 0; i < 40; i++ )\n"
		"\t\t\t\tkept.add ( one.marks, mark { i, 0.5f } );\n"
		"\t\t}\n"
		"\t\tif ( now.number == 3 ) {\n"
		"\t\t\tkept.write ( one.words, \"Closed until morning\" );\n"
		"\t\t\tkept.remove ( one.marks, 0 );\n"
		"\t\t\tkept.insert ( one.marks, 0, mark { 100, 1.0f } );\n"
		"\t\t\tkept.resize ( one.marks, 3 );\n"
		"\t\t\tfor ( mark& each : kept.change ( one.marks ) )\n"
		"\t\t\t\teach.worth *= 2;\n"
		"\t\t}\n"
		"\t\tif ( now.number == 4 ) {\n"
		"\t\t\tkept.clear ( one.marks );\n"
		"\t\t\tkept.write ( one.words, \"\" );\n"
		"\t\t}\n"
		"\t\tif ( now.number == 5 )\n"
		"\t\t\tmake.destroy ( who );\n"
		"\t}\n"
		"}\n"
		"[[lathe::system ( tick ), lathe::after ( paint )]]\n"
		"void look ( lathe::query < const sign& > all, lathe::kept kept, tally& total ) {\n"
		"\tfor ( auto [ one ] : all ) {\n"
		"\t\tconst char* words = kept.words ( one.words );\n"
		"\t\ttotal.letters = 0;\n"
		"\t\ttotal.sum = 0;\n"
		"\t\ttotal.first = words [ 0 ];\n"
		"\t\twhile ( words [ total.letters ] )\n"
		"\t\t\ttotal.letters++;\n"
		"\t\ttotal.marks = kept.count ( one.marks );\n"
		"\t\tfor ( const mark& each : kept.items ( one.marks ) ) {\n"
		"\t\t\ttotal.sum += each.worth;\n"
		"\t\t\ttotal.last = each.worth;\n"
		"\t\t}\n"
		"\t\tlathe::text other;\n"
		"\t\ttotal.refused += kept.write ( other, \"no\" ) ? 0 : 1;\n"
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
			int32_t stored = game.data.alive;
			world::snapshot before;
			kept_tally seen;

			driver_step ( game, plan, 1 );
			driver_step ( game, plan, 2 );
			world::cells_resource ( game, type, seen );
			report.expect ( seen.letters == 4 && seen.first == 'O' && seen.marks == 40 && seen.sum == 780 && seen.last == 39, "words and forty things written by one system are read by the next" );
			world::snapshot_take ( game, before );
			driver_step ( game, plan, 3 );
			world::cells_resource ( game, type, seen );
			report.expect ( seen.letters == 20 && seen.first == 'C' && seen.marks == 3 && seen.sum == 206 && seen.last == 4, "a list is shortened, added to in front and changed in place" );
			driver_step ( game, plan, 4 );
			world::cells_resource ( game, type, seen );
			report.expect ( seen.letters == 0 && seen.marks == 0 && seen.sum == 0, "and emptied" );
			driver_step ( game, plan, 5 );
			report.expect ( game.data.alive == stored, "what an entity kept goes away with it" );
			report.expect ( seen.refused == 3, "a system that only reads the component cannot store anything" );

			uint64_t hash = world::snapshot_hash ( game );

			world::snapshot_restore ( game, before );

			for ( int64_t t = 3; t <= 5; t++ )
				driver_step ( game, plan, t );

			report.expect ( world::snapshot_hash ( game ) == hash, "going back and running the same ticks stores the same again" );

		}

		code::module_host_stop ( host );

	}

	code::load_release ( loaded );
	os::folder_remove_tree ( root );

}

void tests::kept_tests ( suite& into ) {

	into.add ( "kept_text_and_lists_are_changed_by_a_game", kept_text_and_lists_are_changed_by_a_game );

}