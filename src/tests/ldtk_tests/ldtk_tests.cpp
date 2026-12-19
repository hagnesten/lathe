#include "tests/ldtk_tests/ldtk_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "maps/ldtk/ldtk.h"
#include "maps/loading/loading.h"
#include "play/tiling/tiling.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "world/store/store.h"
#include "world/links/hierarchy/hierarchy.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/numbers/random/random.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void tests::ldtk_tile ( stock::json_writer& to, int32_t x, int32_t y, int32_t tile, int32_t flips ) {

	stock::json_begin_object ( to );
	stock::json_key ( to, "px" );
	stock::json_begin_list ( to );
	stock::json_write_integer ( to, x );
	stock::json_write_integer ( to, y );
	stock::json_end ( to );
	stock::json_key ( to, "src" );
	stock::json_begin_list ( to );
	stock::json_write_integer ( to, ( tile % 4 ) * 16 );
	stock::json_write_integer ( to, ( tile / 4 ) * 16 );
	stock::json_end ( to );
	stock::json_key ( to, "f" );
	stock::json_write_integer ( to, flips );
	stock::json_key ( to, "t" );
	stock::json_write_integer ( to, tile );
	stock::json_end ( to );

}

void tests::ldtk_layer_head ( stock::json_writer& to, const char* name, const char* kind, int32_t wide, int32_t high, bool tiled ) {

	stock::json_key ( to, "__identifier" );
	stock::json_write_text ( to, name );
	stock::json_key ( to, "__type" );
	stock::json_write_text ( to, kind );
	stock::json_key ( to, "__cWid" );
	stock::json_write_integer ( to, wide );
	stock::json_key ( to, "__cHei" );
	stock::json_write_integer ( to, high );
	stock::json_key ( to, "__gridSize" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "__opacity" );
	stock::json_write_integer ( to, 1 );
	stock::json_key ( to, "__pxTotalOffsetX" );
	stock::json_write_integer ( to, 0 );
	stock::json_key ( to, "__pxTotalOffsetY" );
	stock::json_write_integer ( to, 0 );
	stock::json_key ( to, "__tilesetDefUid" );

	if ( tiled )
		stock::json_write_integer ( to, 7 );
	else
		stock::json_write_nothing ( to );

	stock::json_key ( to, "visible" );
	stock::json_write_truth ( to, true );

}

void tests::ldtk_floor ( stock::json_writer& to ) {

	stock::json_begin_object ( to );
	ldtk_layer_head ( to, "Floor", "Tiles", 2, 2, true );
	stock::json_key ( to, "gridTiles" );
	stock::json_begin_list ( to );
	ldtk_tile ( to, 16, 16, 5, 0 );
	stock::json_end ( to );
	stock::json_end ( to );

}

void tests::ldtk_level_head ( stock::json_writer& to, const char* name, int32_t x, int32_t y, int32_t wide, int32_t high ) {

	stock::json_key ( to, "identifier" );
	stock::json_write_text ( to, name );
	stock::json_key ( to, "worldX" );
	stock::json_write_integer ( to, x );
	stock::json_key ( to, "worldY" );
	stock::json_write_integer ( to, y );
	stock::json_key ( to, "pxWid" );
	stock::json_write_integer ( to, wide );
	stock::json_key ( to, "pxHei" );
	stock::json_write_integer ( to, high );

}

void tests::ldtk_project ( bool external, stock::text& project, stock::text& level ) {

	stock::json_writer to;
	const int32_t walls [ 12 ] = { 1, 1, 1, 1, 0, 0, 0, 1, 1, 1, 1, 1 };

	stock::json_begin_object ( to );
	stock::json_key ( to, "jsonVersion" );
	stock::json_write_text ( to, "1.5.3" );
	stock::json_key ( to, "defaultGridSize" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "externalLevels" );
	stock::json_write_truth ( to, external );
	stock::json_key ( to, "defs" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "tilesets" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	stock::json_key ( to, "uid" );
	stock::json_write_integer ( to, 7 );
	stock::json_key ( to, "identifier" );
	stock::json_write_text ( to, "Tiles" );
	stock::json_key ( to, "relPath" );
	stock::json_write_text ( to, "tiles.png" );
	stock::json_key ( to, "pxWid" );
	stock::json_write_integer ( to, 64 );
	stock::json_key ( to, "pxHei" );
	stock::json_write_integer ( to, 32 );
	stock::json_key ( to, "tileGridSize" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "spacing" );
	stock::json_write_integer ( to, 0 );
	stock::json_key ( to, "padding" );
	stock::json_write_integer ( to, 0 );
	stock::json_key ( to, "__cWid" );
	stock::json_write_integer ( to, 4 );
	stock::json_key ( to, "__cHei" );
	stock::json_write_integer ( to, 2 );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_key ( to, "levels" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	ldtk_level_head ( to, "Level_0", 0, 0, 64, 48 );
	stock::json_key ( to, "fieldInstances" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	stock::json_key ( to, "__identifier" );
	stock::json_write_text ( to, "music" );
	stock::json_key ( to, "__type" );
	stock::json_write_text ( to, "String" );
	stock::json_key ( to, "__value" );
	stock::json_write_text ( to, "calm" );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_key ( to, "layerInstances" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	ldtk_layer_head ( to, "Things", "Entities", 4, 3, false );
	stock::json_key ( to, "entityInstances" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	stock::json_key ( to, "__identifier" );
	stock::json_write_text ( to, "Player" );
	stock::json_key ( to, "__pivot" );
	stock::json_begin_list ( to );
	stock::json_write_number ( to, 0.5 );
	stock::json_write_integer ( to, 1 );
	stock::json_end ( to );
	stock::json_key ( to, "__tile" );
	stock::json_begin_object ( to );
	stock::json_key ( to, "tilesetUid" );
	stock::json_write_integer ( to, 7 );
	stock::json_key ( to, "x" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "y" );
	stock::json_write_integer ( to, 0 );
	stock::json_key ( to, "w" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "h" );
	stock::json_write_integer ( to, 16 );
	stock::json_end ( to );
	stock::json_key ( to, "iid" );
	stock::json_write_text ( to, "abc" );
	stock::json_key ( to, "width" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "height" );
	stock::json_write_integer ( to, 16 );
	stock::json_key ( to, "px" );
	stock::json_begin_list ( to );
	stock::json_write_integer ( to, 16 );
	stock::json_write_integer ( to, 32 );
	stock::json_end ( to );
	stock::json_key ( to, "fieldInstances" );
	stock::json_begin_list ( to );
	stock::json_begin_object ( to );
	stock::json_key ( to, "__identifier" );
	stock::json_write_text ( to, "hp" );
	stock::json_key ( to, "__type" );
	stock::json_write_text ( to, "Int" );
	stock::json_key ( to, "__value" );
	stock::json_write_integer ( to, 3 );
	stock::json_end ( to );
	stock::json_begin_object ( to );
	stock::json_key ( to, "__identifier" );
	stock::json_write_text ( to, "rigid_body_2d.kind" );
	stock::json_key ( to, "__type" );
	stock::json_write_text ( to, "Int" );
	stock::json_key ( to, "__value" );
	stock::json_write_integer ( to, 2 );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_begin_object ( to );
	ldtk_layer_head ( to, "Deco", "Tiles", 4, 3, true );
	stock::json_key ( to, "gridTiles" );
	stock::json_begin_list ( to );
	ldtk_tile ( to, 0, 0, 0, 1 );
	ldtk_tile ( to, 0, 0, 1, 0 );
	ldtk_tile ( to, 48, 32, 7, 3 );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_begin_object ( to );
	ldtk_layer_head ( to, "Walls", "IntGrid", 4, 3, true );
	stock::json_key ( to, "intGridCsv" );
	stock::json_begin_list ( to );

	for ( int32_t value : walls )
		stock::json_write_integer ( to, value );

	stock::json_end ( to );
	stock::json_key ( to, "autoLayerTiles" );
	stock::json_begin_list ( to );
	ldtk_tile ( to, 0, 0, 2, 0 );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_begin_object ( to );
	ldtk_level_head ( to, "Level_1", 64, 16, 32, 32 );
	stock::json_key ( to, "externalRelPath" );

	if ( external )
		stock::json_write_text ( to, "world/Level_1.ldtkl" );
	else
		stock::json_write_nothing ( to );

	stock::json_key ( to, "layerInstances" );

	if ( external ) {

		stock::json_write_nothing ( to );

	} else {

		stock::json_begin_list ( to );
		ldtk_floor ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	stock::json_end ( to );
	project = stock::text ( to.out.get ( ), to.out.size ( ) );

	stock::json_writer inner;

	stock::json_begin_object ( inner );
	ldtk_level_head ( inner, "Level_1", 64, 16, 32, 32 );
	stock::json_key ( inner, "layerInstances" );
	stock::json_begin_list ( inner );
	ldtk_floor ( inner );
	stock::json_end ( inner );
	stock::json_end ( inner );
	level = stock::text ( inner.out.get ( ), inner.out.size ( ) );

}

stock::text tests::ldtk_swapped ( const stock::text& text, const char* from, const char* to ) {

	int32_t at = text.find ( from );

	if ( at < 0 )
		return text;

	return stock::text ( stock::writer ( ).add ( text.part ( 0, at ) ).add ( to ).add ( text.part ( at + stock::length ( from ), text.size ( ) - at - stock::length ( from ) ) ).get ( ) );

}

void tests::ldtk_reads_levels_layers_and_entities ( check& report ) {

	stock::text project;
	stock::text level;
	maps::map_document read;
	stock::text why;

	ldtk_project ( false, project, level );

	if ( !report.expect ( maps::ldtk_read ( project.get ( ), project.size ( ), read, why ), why.get ( ) ) )
		return;

	report.expect ( read.tile_width == 16 && read.tilesets.count ( ) == 1 && read.tilesets [ 0 ].first == 1 && read.tilesets [ 0 ].uid == 7 && read.tilesets [ 0 ].count == 8 && read.tilesets [ 0 ].columns == 4 && read.tilesets [ 0 ].image == "tiles.png", "the tileset definition gives its picture, its grid and the gids its tiles take" );
	report.expect ( read.levels.count ( ) == 2 && read.levels [ 0 ].name == "Level_0" && read.levels [ 1 ].x == 64.0 && read.levels [ 1 ].y == 16.0 && read.levels [ 0 ].properties.count ( ) == 1 && read.levels [ 0 ].properties [ 0 ].value == "calm", "levels keep their names, places in the world and fields" );

	if ( !report.expect ( read.layers.count ( ) == 6, "the bottom layer comes first, an int grid's auto tiles and stacked tiles get layers of their own" ) )
		return;

	const maps::map_layer& walls = read.layers [ 0 ];
	const maps::map_layer& auto_tiles = read.layers [ 1 ];
	const maps::map_layer& deco = read.layers [ 2 ];
	const maps::map_layer& stacked = read.layers [ 3 ];
	const maps::map_layer& things = read.layers [ 4 ];
	const maps::map_layer& floor = read.layers [ 5 ];

	report.expect ( walls.kind == maps::map_layer_kind::INTS && walls.cells.count ( ) == 12 && walls.cells [ 3 ] == 1 && walls.cells [ 4 ] == 0 && walls.cells [ 7 ] == 1, "an int grid keeps its values cell by cell" );
	report.expect ( auto_tiles.kind == maps::map_layer_kind::TILES && auto_tiles.name == "Walls" && auto_tiles.cells [ 0 ] == 3, "its auto layer tiles become a tile layer" );
	report.expect ( deco.cells [ 0 ] == ( 1u | MAP_FLIP_X ) && deco.cells [ 11 ] == ( 8u | MAP_FLIP_X | MAP_FLIP_Y ) && stacked.name == "Deco 2" && stacked.cells [ 0 ] == 2, "tiles keep their flips, and a tile stacked on another goes to a second layer" );
	report.expect ( things.kind == maps::map_layer_kind::OBJECTS && things.objects.count ( ) == 1 && things.objects [ 0 ].kind == "Player" && things.objects [ 0 ].x == 8.0 && things.objects [ 0 ].y == 32.0 && things.objects [ 0 ].gid == 2 && things.objects [ 0 ].shape == maps::map_shape::TILE && things.objects [ 0 ].properties.count ( ) == 3 && things.objects [ 0 ].properties [ 1 ].value == "3", "an entity is placed from its pivot, shows its tile and keeps its iid and fields" );
	report.expect ( floor.level == 1 && floor.cells [ 3 ] == 6, "and the second level's layers belong to it" );

}

void tests::ldtk_reads_external_levels ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-ldtk", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text project;
	stock::text level;
	maps::map_document read;
	stock::text why;
	stock::text path = stock::path_join ( root, stock::text ( "world.ldtk" ) );

	ldtk_project ( true, project, level );
	os::folder_create ( stock::path_join ( root, stock::text ( "world" ) ) );
	os::file_replace ( path, project.get ( ), project.size ( ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "world/Level_1.ldtkl" ) ), level.get ( ), level.size ( ) );

	report.expect ( maps::map_load ( path, read, why ) && read.layers.count ( ) == 6 && read.layers [ 5 ].level == 1 && read.layers [ 5 ].cells [ 3 ] == 6 && read.tilesets [ 0 ].image == stock::path_normalize ( stock::path_join ( root, stock::text ( "tiles.png" ) ) ), why.empty ( ) ? "a level saved in a file of its own is read from beside the project" : why.get ( ) );

	stock::list < stock::text > beside;

	maps::loading_side_files ( path, beside );
	report.expect ( beside.count ( ) == 2 && beside [ 0 ] == "tiles.png" && beside [ 1 ] == "world/Level_1.ldtkl", "the side files of a project are its tileset pictures and its level files" );

	os::file_remove ( stock::path_join ( root, stock::text ( "world/Level_1.ldtkl" ) ) );
	report.expect ( !maps::map_load ( path, read, why ) && why.find ( "cannot read" ) >= 0, why.get ( ) );
	os::folder_remove_tree ( root );

}

void tests::ldtk_refuses_damaged_projects_with_reasons ( check& report ) {

	stock::text project;
	stock::text level;
	maps::map_document read;
	stock::text why;

	ldtk_project ( false, project, level );

	auto refused = [ & ] ( const stock::text& text, const char* phrase ) {

		why = stock::text ( );

		bool fine = maps::ldtk_read ( text.get ( ), text.size ( ), read, why );

		return !fine && why.find ( phrase ) >= 0;

	};

	report.expect ( refused ( stock::text ( "{ \"jsonVersion\": " ), "JSON is damaged" ), why.get ( ) );
	report.expect ( refused ( stock::text ( "{ \"levels\": [] }" ), "not an LDtk project" ), why.get ( ) );
	report.expect ( refused ( ldtk_swapped ( project, "\"intGridCsv\":[1,", "\"intGridCsv\":[" ), "int grid Walls holds 11 values for 12 cells" ), why.get ( ) );
	report.expect ( refused ( ldtk_swapped ( project, "\"__type\":\"Tiles\",\"__cWid\":4,\"__cHei\":3,\"__gridSize\":16,\"__opacity\":1,\"__pxTotalOffsetX\":0,\"__pxTotalOffsetY\":0,\"__tilesetDefUid\":7", "\"__type\":\"Tiles\",\"__cWid\":4,\"__cHei\":3,\"__gridSize\":16,\"__opacity\":1,\"__pxTotalOffsetX\":0,\"__pxTotalOffsetY\":0,\"__tilesetDefUid\":null" ), "layer Deco has tiles but names no tileset" ), why.get ( ) );
	report.expect ( refused ( ldtk_swapped ( project, "\"Entities\"", "\"Sounds\"" ), "is of an unknown type Sounds" ), why.get ( ) );
	report.expect ( refused ( ldtk_swapped ( project, "\"px\":[16,32]", "\"py\":[16,32]" ), "entity Player has no place" ), why.get ( ) );
	report.expect ( refused ( ldtk_swapped ( project, "\"__cWid\":4,\"__cHei\":3,\"__gridSize\":16,\"__opacity\":1,\"__pxTotalOffsetX\":0,\"__pxTotalOffsetY\":0,\"__tilesetDefUid\":7", "\"__cWid\":5000,\"__cHei\":3,\"__gridSize\":16,\"__opacity\":1,\"__pxTotalOffsetX\":0,\"__pxTotalOffsetY\":0,\"__tilesetDefUid\":7" ), "4096 cells a side" ), why.get ( ) );

}

void tests::ldtk_survives_mutated_projects ( check& report ) {

	stock::text project;
	stock::text level;
	stock::random_state dice = stock::random_seeded ( 0x1D7C, 9 );
	int32_t read = 0;
	int32_t refused = 0;
	bool quiet = true;

	ldtk_project ( false, project, level );

	for ( int32_t round = 0; round < LDTK_TESTS_MUTATIONS; round++ ) {

		stock::list < char > letters;

		letters.add ( project.get ( ), project.size ( ) );

		int32_t changes = 1 + static_cast < int32_t > ( stock::random_below ( dice, 6 ) );

		for ( int32_t c = 0; c < changes; c++ )
			letters [ static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( letters.count ( ) ) ) ) ] = static_cast < char > ( 32 + stock::random_below ( dice, 95 ) );

		if ( round % 9 == 0 )
			letters.cut ( static_cast < int32_t > ( stock::random_below ( dice, static_cast < uint32_t > ( letters.count ( ) ) ) ) );

		maps::map_document document;
		stock::text why;

		if ( maps::ldtk_read ( letters.data ( ), letters.count ( ), document, why ) ) {

			read++;

		} else {

			refused++;
			quiet = quiet && !why.empty ( );

		}

	}

	stock::writer said;

	said.add ( "1500 damaged projects are read or refused with a reason, never crashing: " ).number ( read ).add ( " read, " ).number ( refused ).add ( " refused" );
	report.expect ( quiet && read + refused == LDTK_TESTS_MUTATIONS && refused > 0, said.get ( ) );

}

void tests::ldtk_editor_makes_levels ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "lathe-worlds", root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return;

	stock::text project;
	stock::text level;
	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::project game;

	ldtk_project ( false, project, level );
	os::folder_create ( stock::path_join ( root, stock::text ( "art" ) ) );
	os::folder_create ( stock::path_join ( root, stock::text ( "project" ) ) );
	os::file_replace ( stock::path_join ( root, stock::text ( "art/world.ldtk" ) ), project.get ( ), project.size ( ) );
	game.file = stock::path_join ( root, stock::text ( "project/test.project" ) );
	game.folder = stock::path_parent ( game.file );
	game.name = stock::text ( "test" );
	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.game = &game;

	int32_t steps = bench.doc.at;
	workshop::action_result made = workshop::actions_command ( registry, at, "entity_create_map path=\"art/world.ldtk\"" );
	world::entity top = made.fine ? world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ) : world::entity ( );
	const world::entity* levels = nullptr;
	int32_t count = top.valid ( ) ? world::hierarchy_children ( bench.game, top, levels ) : 0;

	if ( !report.expect ( top.valid ( ) && count == 2 && bench.doc.at == steps + 1, made.message.get ( ) ) ) {

		os::folder_remove_tree ( root );

		return;

	}

	report.expect ( made.message.starts ( "made world with 5 tile maps, 1 object and 0 pictures in 2 levels at 16" ), made.message.get ( ) );

	world::world& in = bench.game;
	double place [ 3 ] = { };
	const world::entity* layers = nullptr;
	int32_t held = world::hierarchy_children ( in, levels [ 0 ], layers );

	stock::bytes_copy ( place, world::world_read ( in, levels [ 1 ], in.types.position ), 24 );
	report.expect ( place [ 0 ] == 4.0 && place [ 1 ] == -1.0 && held == 5, "each level is an entity at its place in the world, holding its layers" );

	if ( held == 5 ) {

		play::tiling_map map;

		report.expect ( play::tiling_read ( in, layers [ 0 ], map ) && ( !map.picture || !map.picture [ 0 ] ) && map.width == 4 && map.height == 3 && play::tiling_at ( map, 0, 2 ) == 1 && play::tiling_at ( map, 0, 1 ) == 0 && play::tiling_at ( map, 3, 1 ) == 1, "an int grid is a tile map of its values with no picture" );
		report.expect ( play::tiling_read ( in, layers [ 2 ], map ) && map.picture && stock::text ( map.picture ) == "art/tiles.png" && play::tiling_at ( map, 0, 2 ) == 1 && play::tiling_flip_at ( map, 0, 2 ) == TILING_FLIP_X && play::tiling_at ( map, 3, 0 ) == 8 && play::tiling_flip_at ( map, 3, 0 ) == ( TILING_FLIP_X | TILING_FLIP_Y ), "tiles are laid from the level's top left with their flips" );

		const world::entity* players = nullptr;

		if ( report.expect ( world::hierarchy_children ( in, layers [ 4 ], players ) == 1, "the entity layer holds its entity" ) ) {

			world::entity player = players [ 0 ];
			uint32_t kind = 9;
			uint32_t frame = 9;

			stock::bytes_copy ( place, world::world_read ( in, player, in.types.position ), 24 );

			if ( world::world_has ( in, player, in.types.rigid_body_2d ) )
				stock::bytes_copy ( &kind, world::world_read ( in, player, in.types.rigid_body_2d ), 4 );

			if ( world::world_has ( in, player, in.types.sprite_2d ) )
				stock::bytes_copy ( &frame, world::world_read ( in, player, in.types.sprite_2d ) + 40, 4 );

			report.expect ( place [ 0 ] == 1.0 && place [ 1 ] == -1.5 && kind == 2 && frame == 1, "it sits at its middle, shows its tile, and a field naming a component field sets it" );

		}

	}

	workshop::actions_command ( registry, at, "edit_undo" );
	report.expect ( !world::scenes_find ( bench.game, workshop::actions_id ( made.value.get ( ) ) ).valid ( ) && bench.doc.at == steps, "undo takes the whole world away in one step" );
	os::folder_remove_tree ( root );

}

void tests::ldtk_tests ( suite& into ) {

	into.add ( "ldtk_reads_levels_layers_and_entities", ldtk_reads_levels_layers_and_entities );
	into.add ( "ldtk_reads_external_levels", ldtk_reads_external_levels );
	into.add ( "ldtk_refuses_damaged_projects_with_reasons", ldtk_refuses_damaged_projects_with_reasons );
	into.add ( "ldtk_survives_mutated_projects", ldtk_survives_mutated_projects );
	into.add ( "ldtk_editor_makes_levels", ldtk_editor_makes_levels );

}