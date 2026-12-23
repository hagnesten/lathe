#include "tests/keyed_tests/keyed_tests.h"
#include "tests/driver_tests/driver_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "tests/kept_tests/kept_tests.h"
#include "tests/items_tests/items_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "code/build/diagnostics/diagnostics.h"
#include "code/loader/load/load.h"
#include "code/loader/host/host.h"
#include "world/snapshots/snapshots.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "world/patterns/patterns.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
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
	const char* owed = "@4 game::shop.debts @5 9 @6 2\n@5 entity\n@6 entity\n";

	report.expect ( world::scene_apply ( other, level, owed, stock::length ( owed ), why ), why.get ( ) );

	int32_t shop = world::types_find ( other.types, "game::shop" );
	const world::type_record& record = other.types.types [ shop ];
	world::entity one = world::scenes_find ( other, 4 );
	world::world play;
	stock::table < uint64_t, world::entity > links;

	world::world_start ( play );
	play.types = in.types;

	world::entity first = world::world_create_with ( play, &shop, 1 );
	world::entity last = world::world_create_with ( play, &shop, 1 );

	links.set ( world::patterns_entity_key ( world::scenes_find ( other, 5 ) ), last );
	links.set ( world::patterns_entity_key ( world::scenes_find ( other, 6 ) ), first );
	world::patterns_copy ( other, world::world_read ( other, one, shop ), play, world::world_write ( play, first, shop ), record, links );

	for ( const world::field_record& field : record.fields )
		report.expect ( world::patterns_same ( other, world::world_read ( other, one, shop ) + field.offset, play, world::world_read ( play, first, shop ) + field.offset, field, links ), "a map equals its copy even when its entities come in another order there" );

	world::store_handle held;
	int32_t values [ 6 ] = { };

	stock::bytes_copy ( &held, world::world_read ( play, first, shop ) + record.fields [ 2 ].offset, sizeof ( held ) );

	if ( report.same ( world::store_size ( play.data, held ), 24, "a copied map keeps its entries" ) ) {

		stock::bytes_copy ( values, world::store_bytes ( play.data, held ), sizeof ( values ) );
		report.expect ( values [ 2 ] == 2 && values [ 5 ] == 9, "and is sorted by the copies' own numbers" );

	}

	world::world_destroy ( other, world::scenes_find ( other, 5 ) );
	world::world_destroy ( other, world::scenes_find ( other, 6 ) );
	report.expect ( kept_words ( other, level ).find ( "none" ) < 0 && kept_words ( other, level ).find ( "@4 game::shop.debts\n" ) > 0, "keys whose entities are gone are not saved" );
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

int32_t tests::keyed_entry ( world::world& in, const char* name, world::field_kind key, world::field_kind value, int32_t record ) {

	const world::type_record* nested = world::types_at ( in.types, record );
	world::type_record entry;
	stock::text why;
	int32_t made = TYPES_NONE;
	int32_t side = world::field_size ( key );

	entry.name = stock::text ( name );
	entry.role = world::type_role::VALUE;
	entry.align = side;
	entry.size = side + ( nested ? nested->size : side );
	entry.fields.push ( world::field_make ( "key", key, 0 ) );
	entry.fields.push ( world::field_make ( "value", value, side ) );
	entry.fields [ 1 ].record = record;
	world::types_add ( in.types, stock::move ( entry ), made, why );

	return made;

}

void tests::keyed_type ( world::world& in ) {

	world::type_record offer;
	world::type_record shop;
	stock::text why;
	int32_t made = TYPES_NONE;

	offer.name = stock::text ( "game::offer" );
	offer.role = world::type_role::VALUE;
	offer.size = 8;
	offer.align = 4;
	offer.fields.push ( world::field_make ( "cost", world::field_kind::INT32, 0 ) );
	offer.fields.push ( world::field_make ( "off", world::field_kind::FLOAT32, 4 ) );
	world::types_add ( in.types, stock::move ( offer ), made, why );

	int32_t entries [ 3 ];
	const char* names [ 3 ] = { "reach", "offers", "debts" };

	entries [ 0 ] = keyed_entry ( in, "int32_t to float", world::field_kind::INT32, world::field_kind::FLOAT32, TYPES_NONE );
	entries [ 1 ] = keyed_entry ( in, "int32_t to game::offer", world::field_kind::INT32, world::field_kind::RECORD, made );
	entries [ 2 ] = keyed_entry ( in, "lathe::entity to int64_t", world::field_kind::ENTITY, world::field_kind::INT64, TYPES_NONE );
	shop.name = stock::text ( "game::shop" );
	shop.size = 24;
	shop.align = 8;

	for ( int32_t i = 0; i < 3; i++ ) {

		world::field_record field = world::field_make ( names [ i ], world::field_kind::BUFFER, i * 8 );

		field.item = world::field_kind::RECORD;
		field.item_record = entries [ i ];
		field.keyed = true;
		shop.fields.push ( stock::move ( field ) );

	}

	world::types_add ( in.types, stock::move ( shop ), made, why );

}

stock::text tests::keyed_line ( const char* line, uint64_t one ) {

	stock::text whole ( line );
	int32_t at = whole.find ( "id=@1 " );

	if ( at < 0 )
		return whole;

	return stock::writer ( ).add ( whole.part ( 0, at ) ).add ( "id=@" ).natural ( one ).add ( whole.part ( at + 5, whole.size ( ) - at - 5 ) ).take ( );

}

void tests::keyed_entries_change_by_actions ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );
	keyed_type ( bench.game );

	uint64_t one = workshop::journal_create ( bench.doc );
	stock::text id = stock::writer ( ).letter ( '@' ).natural ( one ).take ( );

	workshop::journal_set ( bench.doc, one, "game::shop.reach", "5 0.5 1 0.25" );
	bench.at.selection.push ( one );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.reach 1 0.25\n" ).add ( id ).add ( " game::shop.reach 5 0.5" ).get ( ) ), "entries are kept in the order of their keys" );

	const char* good [ 7 ] = { "list_add field=game::shop.reach", "list_add field=game::shop.reach", "list_add field=game::shop.reach values=\"-4 9\"", "list_remove field=game::shop.reach from=1", "field_set id=@1 field=game::shop.reach.0.key values=30", "field_set id=@1 field=game::shop.reach.3.value values=8", "list_add field=game::shop.offers" };
	const char* after [ 7 ] = { "0 0.0|1 0.25|5 0.5", "0 0.0|1 0.25|2 0.0|5 0.5", "-4 9.0|0 0.0|1 0.25|2 0.0|5 0.5", "-4 9.0|1 0.25|2 0.0|5 0.5", "1 0.25|2 0.0|5 0.5|30 9.0", "1 0.25|2 0.0|5 0.5|30 8.0", "0 0 0.0" };

	for ( int32_t i = 0; i < 7; i++ ) {

		int32_t steps = bench.doc.at;
		workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, keyed_line ( good [ i ], one ).get ( ) );
		stock::text start = stock::writer ( ).add ( id ).add ( i == 6 ? " game::shop.offers " : " game::shop.reach " ).take ( );
		stock::writer wanted;

		wanted.add ( start );

		for ( const char* at = after [ i ]; *at; at++ )
			if ( *at == '|' )
				wanted.letter ( '\n' ).add ( start );
			else
				wanted.letter ( *at );

		report.expect ( said.fine && items_line ( bench, wanted.get ( ) ), stock::writer ( ).add ( good [ i ] ).add ( ": " ).add ( said.message ).add ( "\n" ).add ( journal_text ( bench ) ).get ( ) );
		report.same ( bench.doc.at, steps + 1, "each change is one step" );

	}

	stock::text before = journal_text ( bench );
	const char* bad [ 7 ] = { "field_set id=@1 field=game::shop.reach.0.key values=5", "list_add field=game::shop.reach values=\"2 1\"", "list_move field=game::shop.reach from=0 place=2", "list_add field=game::shop.reach place=0", "field_set id=@1 field=game::shop.reach.9.value values=1", "field_set id=@1 field=game::shop.reach.0.other values=1", "field_set id=@1 field=game::shop.reach.0.key values=1.5" };

	for ( const char* line : bad ) {

		workshop::action_result said = workshop::actions_command ( bench.registry, bench.at, keyed_line ( line, one ).get ( ) );

		report.expect ( !said.fine && said.message.find ( "needs id" ) < 0 && !said.message.empty ( ) && journal_text ( bench ) == before, stock::writer ( ).add ( line ).add ( ": " ).add ( said.message ).get ( ) );

	}

	report.expect ( workshop::actions_command ( bench.registry, bench.at, keyed_line ( "field_set id=@1 field=game::shop.offers.0.value.cost values=12", one ).get ( ) ).fine && items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.offers 0 12 0.0" ).get ( ) ), "a path reaches a field of an entry's value" );

	while ( bench.doc.at > 2 )
		workshop::journal_undo ( bench.doc );

	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.reach 1 0.25\n" ).add ( id ).add ( " game::shop.reach 5 0.5" ).get ( ) ), "undoing every step brings the first entries back" );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "list_add field=game::shop.debts" ).fine && items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.debts none 0" ).get ( ) ), "a new entry may wait for its entity" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, "list_add field=game::shop.debts" ).fine, "but only one at a time" );

	uint64_t friendly = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, one, "game::shop.debts.0.key", stock::writer ( ).letter ( '@' ).natural ( friendly ).get ( ) );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.debts @" ).natural ( friendly ).add ( " 0" ).get ( ) ), "and takes it when chosen" );
	bench.at.selection.clear ( );
	bench.at.selection.push ( friendly );
	report.expect ( workshop::actions_command ( bench.registry, bench.at, "selection_destroy" ).fine && items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.debts" ).get ( ) ), "deleting that entity takes its entry away" );
	workshop::journal_undo ( bench.doc );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.debts @" ).natural ( friendly ).add ( " 0" ).get ( ) ), "and undo brings both back" );

}

void tests::keyed_entries_are_edited_in_the_inspector ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	keyed_type ( bench.game );

	uint64_t one = workshop::journal_create ( bench.doc );
	stock::text id = stock::writer ( ).letter ( '@' ).natural ( one ).take ( );

	workshop::journal_set ( bench.doc, one, "game::shop.reach", "11 0.5 44 0.75" );
	workshop::journal_set ( bench.doc, one, "game::shop.offers", "7 70 0.125" );
	shell_bench_open ( bench );
	made.selected = one;
	made.opened_lists.push ( stock::text ( "game::shop.reach" ) );
	made.opened_lists.push ( stock::text ( "game::shop.offers" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	gui::node key;
	gui::node value;
	gui::node other;
	gui::node cost;

	if ( !shell_take ( report, shell_field ( made, "11" ), "the first key", key ) || !shell_take ( report, shell_field ( made, "0.5" ), "its value", value ) || !shell_take ( report, shell_field ( made, "0.75" ), "the second value", other ) || !shell_take ( report, shell_field ( made, "70" ), "a field of a value with several", cost ) )
		return;

	report.expect ( key.y == value.y && key.height == value.height && key.x + key.width < value.x, "a key and its value share a row" );
	report.expect ( value.x == other.x && value.width == other.width && cost.x == value.x, "values stand in one column" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Cost" ) && shell_node ( made, gui::node_kind::TEXT, "Off" ), "a value with several fields lists them by name" );
	report.same ( items_count ( made, gui::node_kind::BUTTON, "Remove item" ), 3, "each entry can be removed once" );
	shell_frame_at ( made, &key, false );
	shell_frame_at ( made, &key, true );
	shell_frame_at ( made, &key, false );

	for ( int32_t i = 0; i < 2; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &key, false );

	}

	made.ui.keys.typed = stock::text ( "90" );
	shell_frame_at ( made, &key, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &key, false );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.reach 44 0.75\n" ).add ( id ).add ( " game::shop.reach 90 0.5" ).get ( ) ), "typing another key moves the entry to its place" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::BUTTON, "Add item" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.reach 0 0.0\n" ).add ( id ).add ( " game::shop.reach 44 0.75" ).get ( ) ), "Add item brings the first free key" );
	shell_click ( made, gui::node_kind::BUTTON, "Remove item" );
	report.expect ( !items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.reach 0 0.0" ).get ( ) ), "and its cross takes it away" );

}

void tests::keyed_keys_are_picked_in_the_finder ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );
	keyed_type ( bench.game );

	uint64_t one = workshop::journal_create ( bench.doc );
	uint64_t baker = workshop::journal_create ( bench.doc );
	uint64_t smith = workshop::journal_create ( bench.doc );
	stock::text id = stock::writer ( ).letter ( '@' ).natural ( one ).take ( );

	workshop::journal_set ( bench.doc, baker, "name.value", "\"Baker\"" );
	workshop::journal_set ( bench.doc, smith, "name.value", "\"Smith\"" );
	workshop::journal_set ( bench.doc, one, "game::shop.debts", stock::writer ( ).letter ( '@' ).natural ( baker ).add ( " 15" ).get ( ) );
	shell_bench_open ( bench );
	made.selected = one;
	made.opened_lists.push ( stock::text ( "game::shop.debts" ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( shell_field ( made, "Baker" ), "a key that is an entity shows its name" );
	shell_click ( made, gui::node_kind::BUTTON, "Pick" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( made.finder.open && made.finder.target.active && made.finder.target.title == "Shop Debts", stock::writer ( ).add ( "its button opens the finder for the map: " ).add ( made.finder.target.title ).add ( ", " ).add ( made.status ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t steps = bench.doc.at;

	shell_click ( made, gui::node_kind::MENU_ITEM, "Smith" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( items_line ( bench, stock::writer ( ).add ( id ).add ( " game::shop.debts @" ).natural ( smith ).add ( " 15" ).get ( ) ) && shell_field ( made, "Smith" ), "picking another entity makes it the key and keeps the value" );
	report.same ( bench.doc.at, steps + 1, "in one step" );
	report.expect ( !workshop::actions_command ( bench.registry, bench.at, keyed_line ( "field_pick id=@1 field=game::shop.debts.0.value", one ).get ( ) ).fine, "a value that is a number has nothing to pick" );

}

void tests::keyed_tests ( suite& into ) {

	into.add ( "keyed_maps_are_changed_by_a_game", keyed_maps_are_changed_by_a_game );
	into.add ( "keyed_maps_with_wrong_keys_are_refused", keyed_maps_with_wrong_keys_are_refused );
	into.add ( "keyed_entries_change_by_actions", keyed_entries_change_by_actions );
	into.add ( "keyed_entries_are_edited_in_the_inspector", keyed_entries_are_edited_in_the_inspector );
	into.add ( "keyed_keys_are_picked_in_the_finder", keyed_keys_are_picked_in_the_finder );

}