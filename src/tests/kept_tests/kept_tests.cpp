#include "tests/kept_tests/kept_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "world/cells/cells.h"
#include "world/snapshots/snapshots.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "world/records/records.h"
#include "world/patterns/patterns.h"
#include "workshop/journal/journal.h"
#include "stock/memory/bytes/bytes.h"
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
		"struct [[lathe::value]] mark { int32_t worth = 0; float x = 0; };\n"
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
		"[[lathe::system ( tick, after ( paint ) )]]\n"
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

int32_t tests::kept_type ( world::world& in ) {

	const char* names [ 4 ] = { "steps", "corners", "friends", "packed" };
	const world::field_kind kinds [ 4 ] = { world::field_kind::INT32, world::field_kind::RECORD, world::field_kind::ENTITY, world::field_kind::UINT8 };
	world::type_record record;
	stock::text why;
	int32_t made = TYPES_NONE;

	record.name = stock::text ( "game::route" );
	record.size = 32;
	record.align = 8;

	for ( int32_t i = 0; i < 4; i++ ) {

		world::field_record field = world::field_make ( names [ i ], world::field_kind::BUFFER, i * 8 );

		field.item = kinds [ i ];
		field.item_record = kinds [ i ] == world::field_kind::RECORD ? in.types.vector3 : TYPES_NONE;
		record.fields.push ( stock::move ( field ) );

	}

	world::types_add ( in.types, stock::move ( record ), made, why );

	return made;

}

stock::text tests::kept_words ( const world::world& in, uint32_t scene ) {

	stock::lines_writer out;

	world::scene_write_scene ( in, scene, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

void tests::kept_lists_are_written_as_values ( check& report ) {

	const char* scene = "lathe scene 1\n@4 entity\n@4 game::route.steps 3 -1 70000\n@4 game::route.corners 1.0 2.0 3.0 0.5 0.0 -4.0\n@4 game::route.friends @4 none @9\n@4 game::route.packed \"01ff\"\n@9 entity\n@9 game::route.steps\n@9 game::route.corners\n@9 game::route.friends\n@9 game::route.packed \"\"\n";
	const char* older = "lathe scene 1\n@4 entity\n@4 game::route.steps \"03000000ffffffff\"\n";
	world::world game;
	world::world again;
	world::scene_set set;
	world::scene_set second;
	stock::text why;

	world::world_start ( game );
	world::world_start ( again );

	int32_t type = kept_type ( game );

	kept_type ( again );
	world::scenes_start ( set, 1 );
	world::scenes_start ( second, 1 );

	uint32_t level = world::scenes_load ( game, set, "level", scene, stock::length ( scene ), why );

	if ( !report.expect ( level != SCENE_NONE, why.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( game, 4 );
	world::entity other = world::scenes_find ( game, 9 );
	const uint8_t* cell = world::world_read ( game, one, type );
	world::store_handle lists [ 4 ];
	int32_t steps [ 3 ] = { };
	world::entity friends [ 3 ];

	stock::bytes_copy ( lists, cell, sizeof ( lists ) );
	report.expect ( world::store_size ( game.data, lists [ 0 ] ) == 12 && world::store_size ( game.data, lists [ 1 ] ) == 24 && world::store_size ( game.data, lists [ 2 ] ) == 24 && world::store_size ( game.data, lists [ 3 ] ) == 2, "each list holds as many items as its line has" );
	stock::bytes_copy ( steps, world::store_bytes ( game.data, lists [ 0 ] ), sizeof ( steps ) );
	stock::bytes_copy ( friends, world::store_bytes ( game.data, lists [ 2 ] ), sizeof ( friends ) );
	report.expect ( steps [ 0 ] == 3 && steps [ 1 ] == -1 && steps [ 2 ] == 70000, "numbers are read in order" );
	report.expect ( friends [ 0 ] == one && !friends [ 1 ].valid ( ) && friends [ 2 ] == other, "an item can name an entity further down in the scene" );
	report.expect ( kept_words ( game, level ) == scene, "a scene is written the way it was read" );

	stock::text words = kept_words ( game, level );
	uint32_t copied = world::scenes_load ( again, second, "level", words.get ( ), words.size ( ), why );

	report.expect ( copied != SCENE_NONE && kept_words ( again, copied ) == words, "and is the same after another round" );
	report.expect ( world::scene_set_line ( game, level, older + 24, stock::length ( older ) - 24, why ), why.get ( ) );
	report.expect ( kept_words ( game, level ).find ( "@4 game::route.steps 3 -1\n" ) > 0, "a list from an older scene is read and written as values" );
	report.expect ( !world::scene_set_line ( game, level, "@4 game::route.corners 1 2 3 4\n", 31, why ) && kept_words ( game, level ).find ( "@4 game::route.corners 1.0 2.0 3.0 0.5 0.0 -4.0\n" ) > 0, "a line that ends in the middle of an item changes nothing" );
	report.expect ( !world::scene_set_line ( game, level, "@4 game::route.steps 1 2.5\n", 27, why ), "an item is held to its kind" );
	report.expect ( world::scene_set_line ( game, level, "@4 game::route.steps\n", 21, why ) && kept_words ( game, level ).find ( "@4 game::route.steps\n" ) > 0, "a line without values empties the list" );

}
void tests::kept_lists_follow_their_entities ( check& report ) {

	const char* scene = "lathe scene 1\n@4 entity\n@4 game::route.steps 3 -1\n@4 game::route.corners 1 2 3\n@4 game::route.friends @4 @9 @9\n@4 game::route.packed \"01ff\"\n@9 entity\n@9 game::route.steps\n@9 game::route.corners\n@9 game::route.friends @4\n@9 game::route.packed \"\"\n";
	world::world game;
	world::world play;
	world::scene_set set;
	stock::text why;

	world::world_start ( game );
	world::world_start ( play );

	int32_t type = kept_type ( game );
	int32_t there = kept_type ( play );

	world::scenes_start ( set, 1 );

	uint32_t level = world::scenes_load ( game, set, "level", scene, stock::length ( scene ), why );

	if ( !report.expect ( level != SCENE_NONE, why.get ( ) ) )
		return;

	world::entity one = world::scenes_find ( game, 4 );
	world::entity other = world::scenes_find ( game, 9 );
	world::entity first = world::world_create_with ( play, &there, 1 );
	world::entity last = world::world_create_with ( play, &there, 1 );
	stock::table < uint64_t, world::entity > links;
	const world::type_record& record = game.types.types [ type ];

	links.set ( world::patterns_entity_key ( one ), last );
	links.set ( world::patterns_entity_key ( other ), first );
	world::patterns_copy ( game, world::world_read ( game, one, type ), play, world::world_write ( play, last, there ), record, links );

	world::store_handle held;
	world::entity friends [ 3 ];

	stock::bytes_copy ( &held, world::world_read ( play, last, there ) + record.fields [ 2 ].offset, sizeof ( held ) );

	if ( !report.same ( world::store_size ( play.data, held ), 24, "a copy in another world has as many items" ) )
		return;

	stock::bytes_copy ( friends, world::store_bytes ( play.data, held ), sizeof ( friends ) );
	report.expect ( friends [ 0 ] == last && friends [ 1 ] == first && friends [ 2 ] == first, "and each item names the copy of its entity" );

	for ( const world::field_record& field : record.fields )
		report.expect ( world::patterns_same ( game, world::world_read ( game, one, type ) + field.offset, play, world::world_read ( play, last, there ) + field.offset, field, links ), "a list equals its copy" );

	stock::bytes_copy ( world::store_bytes ( play.data, held ), &last, sizeof ( last ) );
	stock::bytes_copy ( world::store_bytes ( play.data, held ) + 8, &last, sizeof ( last ) );
	report.expect ( !world::patterns_same ( game, world::world_read ( game, one, type ) + record.fields [ 2 ].offset, play, world::world_read ( play, last, there ) + record.fields [ 2 ].offset, record.fields [ 2 ], links ), "until an item names someone else" );

	stock::json_writer spoken;

	world::record_write ( game, record, world::world_read ( game, one, type ), spoken );
	report.expect ( stock::text ( spoken.out.get ( ), spoken.out.size ( ) ).find ( "\"friends\":[4,9,9]" ) > 0, "as json a list is a list" );

	const char* asked = "{\"steps\":[7,8,9],\"corners\":[{\"x\":1,\"y\":2,\"z\":3},{\"x\":4}],\"friends\":[9,null],\"packed\":\"aa\"}";
	const char* wrong [ 3 ] = { "{\"steps\":[1,2.5]}", "{\"steps\":\"0100\"}", "{\"steps\":[1],\"friends\":[77]}" };
	stock::json_document document;

	report.expect ( stock::json_read ( asked, stock::length ( asked ), document ) && world::record_read ( game, record, world::world_write ( game, one, type ), document, 0, why ), why.get ( ) );

	stock::text words = kept_words ( game, level );

	report.expect ( words.find ( "@4 game::route.steps 7 8 9\n@4 game::route.corners 1.0 2.0 3.0 4.0 0.0 0.0\n@4 game::route.friends @9 none\n@4 game::route.packed \"aa\"\n" ) > 0, "and lists are read from json with any number of items" );

	for ( const char* one_wrong : wrong ) {

		stock::json_document bad;

		report.expect ( stock::json_read ( one_wrong, stock::length ( one_wrong ), bad ) && !world::record_read ( game, record, world::world_write ( game, one, type ), bad, 0, why ) && kept_words ( game, level ) == words, "a list with one wrong item changes nothing" );

	}

	workshop::document doc;

	workshop::journal_open ( doc, "level", game, set, level );
	report.expect ( workshop::journal_destroy ( doc, 9 ) && kept_words ( game, level ).find ( "@4 game::route.friends none none\n" ) > 0, "deleting an entity empties the items that named it" );
	report.expect ( workshop::journal_undo ( doc ) && kept_words ( game, level ) == words, "and undo brings both back" );

}

void tests::kept_tests ( suite& into ) {

	into.add ( "kept_lists_follow_their_entities", kept_lists_follow_their_entities );	into.add ( "kept_lists_are_written_as_values", kept_lists_are_written_as_values );
	into.add ( "kept_text_and_lists_are_changed_by_a_game", kept_text_and_lists_are_changed_by_a_game );

}