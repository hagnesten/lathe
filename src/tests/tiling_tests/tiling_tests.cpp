#include "tests/tiling_tests/tiling_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "play/tiling/tiling.h"
#include "play/drawing/drawing.h"
#include "workshop/views/inspector/inspector.h"
#include "world/resources/resources.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "world/types/types.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

world::entity tests::tiling_map_make ( world::world& game, uint32_t width, uint32_t height, const char* picture ) {

	world::entity one = drawing_entity ( game, 0.0, 0.0, 0.0 );
	lathe::tile_map_2d map;
	world::store_handle path;

	map.width = width;
	map.height = height;
	map.columns = 4;
	map.rows = 2;

	uint8_t* cell = world::world_add ( game, one, game.types.tile_map_2d );

	stock::bytes_copy ( cell, &map, sizeof ( lathe::tile_map_2d ) );

	if ( picture ) {

		world::store_text_set ( game.data, path, picture );
		stock::bytes_copy ( cell, &path, 8 );

	}

	return one;

}

void tests::tiling_types_match_the_sdk ( check& report ) {

	world::world game;
	lathe::tile_map_2d look;

	world::world_start ( game );

	const world::type_record* tiles = world::types_at ( game.types, game.types.tile_map_2d );

	stock::writer said;

	said.add ( "tile_map_2d has the SDK's layout: " ).number ( tiles ? tiles->size : -1 ).add ( " bytes here, " ).number ( static_cast < int64_t > ( sizeof ( lathe::tile_map_2d ) ) ).add ( " in the SDK" );
	report.expect ( tiles && tiles->size == static_cast < int32_t > ( sizeof ( lathe::tile_map_2d ) ) && tiles->size == TYPES_TILE_MAP_2D_SIZE, said.get ( ) );
	report.expect ( tiles && stock::bytes_equal ( tiles->defaults.data ( ) + 16, reinterpret_cast < const uint8_t* > ( &look ) + 16, 42 ), "and its defaults: white, one-unit cells, a one-cell sheet and a map sixteen cells square" );

}

void tests::tiling_cells_paint_and_read_back ( check& report ) {

	world::world game;
	play::tiling_map map;

	world::world_start ( game );

	world::entity one = tiling_map_make ( game, 4, 3, "tiles.png" );

	report.expect ( play::tiling_read ( game, one, map ) && map.width == 4 && map.height == 3 && !map.cells && play::tiling_at ( map, 0, 0 ) == 0, "a new map has no cells stored and reads empty everywhere" );
	report.expect ( play::tiling_set ( game, one, 0, 0, 3 ) && play::tiling_set ( game, one, 3, 2, 7 ) && play::tiling_set ( game, one, 1, 2, 2 ), "cells inside the map are painted" );
	report.expect ( !play::tiling_set ( game, one, 4, 0, 1 ) && !play::tiling_set ( game, one, 0, 3, 1 ) && !play::tiling_set ( game, one, -1, 0, 1 ) && !play::tiling_set ( game, one, 0, 0, 70000 ), "cells outside it, and values past sixteen bits, are refused" );

	play::tiling_read ( game, one, map );
	report.expect ( map.stored_width == 4 && map.stored_height == 3 && play::tiling_at ( map, 0, 0 ) == 3 && play::tiling_at ( map, 3, 2 ) == 7 && play::tiling_at ( map, 1, 2 ) == 2 && play::tiling_at ( map, 2, 1 ) == 0, "and read back where they were painted" );

	uint32_t wider = 6;

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &wider, 4 );
	report.expect ( play::tiling_set ( game, one, 5, 1, 4 ), "after the map is made wider, the new columns take paint" );

	play::tiling_read ( game, one, map );
	report.expect ( map.stored_width == 6 && play::tiling_at ( map, 0, 0 ) == 3 && play::tiling_at ( map, 3, 2 ) == 7 && play::tiling_at ( map, 5, 1 ) == 4, "and the cells already painted keep their places" );

	uint32_t narrower = 2;

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &narrower, 4 );
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_at ( map, 3, 2 ) == 0 && play::tiling_at ( map, 0, 0 ) == 3, "a narrower map hides the cells past its edge" );

	stock::bytes_copy ( world::world_write ( game, one, game.types.tile_map_2d ) + 48, &wider, 4 );
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_at ( map, 3, 2 ) == 7, "and shows them again when widened, since nothing was thrown away" );
	report.expect ( play::tiling_set ( game, one, 0, 0, 0 ) && play::tiling_read ( game, one, map ) && play::tiling_at ( map, 0, 0 ) == 0, "painting zero erases a cell" );

	const world::type_record* tiles = world::types_at ( game.types, game.types.tile_map_2d );
	const uint8_t* cell = world::world_read ( game, one, game.types.tile_map_2d );
	world::entity fresh = tiling_map_make ( game, 2, 2, nullptr );

	report.expect ( tiles && workshop::views_field_buffer ( game, tiles->fields [ 1 ], cell + tiles->fields [ 1 ].offset ) == "40 bytes" && workshop::views_field_buffer ( game, tiles->fields [ 1 ], world::world_read ( game, fresh, game.types.tile_map_2d ) + tiles->fields [ 1 ].offset ) == "Empty", "the inspector shows the cells' size, not their bytes: a six by three map holds forty" );

}

void tests::tiling_cells_survive_a_scene_round_trip ( check& report ) {

	world::world game;
	world::world loaded;
	stock::lines_writer out;
	stock::text why;
	play::tiling_map map;

	world::world_start ( game );
	world::world_start ( loaded );

	world::entity one = tiling_map_make ( game, 5, 4, "art/tiles.png" );

	play::tiling_set ( game, one, 0, 0, 1 );
	play::tiling_set ( game, one, 4, 3, 9 );
	play::tiling_set ( game, one, 2, 1, 300 );
	world::scene_write ( game, out );

	stock::text written ( out.out.get ( ), out.out.size ( ) );

	report.expect ( written.find ( "tile_map_2d.cells" ) >= 0 && written.find ( "tile_map_2d.picture \"art/tiles.png\"" ) >= 0, written.get ( ) );

	if ( !report.expect ( world::scene_read ( loaded, written.get ( ), written.size ( ), why ), why.empty ( ) ? "the scene reads back" : why.get ( ) ) )
		return;

	world::entity back;

	for ( int32_t index = 0; index < loaded.entities.slots.count ( ) && !back.valid ( ); index++ ) {

		world::entity at = world::entities_at ( loaded.entities, static_cast < uint32_t > ( index ) );

		if ( at.valid ( ) && world::world_has ( loaded, at, loaded.types.tile_map_2d ) )
			back = at;

	}

	report.expect ( play::tiling_read ( loaded, back, map ) && play::tiling_at ( map, 0, 0 ) == 1 && play::tiling_at ( map, 4, 3 ) == 9 && play::tiling_at ( map, 2, 1 ) == 300 && play::tiling_at ( map, 1, 1 ) == 0 && map.picture && stock::text ( map.picture ) == "art/tiles.png", "the painted cells and the sheet come back from the scene file" );

}

void tests::tiling_draws_painted_cells_from_the_sheet ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;

	world::world_start ( game );
	output.given = &seen;
	output.shape = drawing_record;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity one = tiling_map_make ( game, 8, 4, "art/tiles.png" );

	play::tiling_set ( game, one, 0, 0, 1 );
	play::tiling_set ( game, one, 2, 1, 6 );
	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	if ( !report.expect ( seen.pictures.count ( ) == 2 && seen.shapes.empty ( ), "each painted cell is one picture, and empty cells draw nothing" ) )
		return;

	const code::module_picture& first = seen.pictures [ 0 ];
	const code::module_picture& second = seen.pictures [ 1 ];

	report.expect ( seen.picture_paths [ 0 ] == "art/tiles.png" && first.crisp, "cells come from the map's sheet, crisp unless smooth is on" );
	report.expect ( drawing_near ( first.center [ 0 ], 105.0f ) && drawing_near ( first.center [ 1 ], 45.0f ) && drawing_near ( first.size [ 0 ], 10.0f ) && drawing_near ( first.size [ 1 ], 10.0f ), "cell 0, 0 sits just up and right of the map's place, ten pixels square at ten pixels a unit" );
	report.expect ( drawing_near ( first.window [ 0 ], 0.0f ) && drawing_near ( first.window [ 1 ], 0.0f ) && drawing_near ( first.window [ 2 ], 0.25f ) && drawing_near ( first.window [ 3 ], 0.5f ), "value 1 is the sheet's first cell" );
	report.expect ( drawing_near ( second.center [ 0 ], 125.0f ) && drawing_near ( second.center [ 1 ], 35.0f ) && drawing_near ( second.window [ 0 ], 0.25f ) && drawing_near ( second.window [ 1 ], 0.5f ), "value 6 at column 2, row 1 is the second cell of the sheet's second row, two units right and one up" );

}

void tests::tiling_draws_only_cells_in_view ( check& report ) {

	world::world game;
	world::schedule plan;
	code::module_output output;
	drawing_seen seen;
	lathe::view facts;

	world::world_start ( game );
	output.given = &seen;
	output.picture = drawing_picture_record;
	play::drawing_add ( plan, &output );
	world::schedule_build ( plan );
	facts.width = 200;
	facts.height = 100;
	stock::bytes_copy ( world::resource_add ( game, game.types.view ), &facts, sizeof ( lathe::view ) );

	world::entity one = tiling_map_make ( game, 200, 200, "art/tiles.png" );
	double place [ 3 ] = { -100.0, -100.0, 0.0 };

	stock::bytes_copy ( world::world_write ( game, one, game.types.position ), place, 24 );

	for ( int32_t y = 0; y < 200; y++ )
		for ( int32_t x = 0; x < 200; x++ )
			play::tiling_set ( game, one, x, y, 1 );

	world::schedule_run_phase ( plan, game, world::phase::DRAW, nullptr );

	stock::writer said;

	said.add ( "a 200 by 200 map seen twenty units across and ten high draws only the cells near the view: " ).number ( seen.pictures.count ( ) );
	report.expect ( seen.pictures.count ( ) >= 200 && seen.pictures.count ( ) <= 24 * 14, said.get ( ) );

}

void tests::tiling_finds_the_cell_under_a_point ( check& report ) {

	world::world game;
	play::tiling_map map;
	int32_t x = -1;
	int32_t y = -1;

	world::world_start ( game );

	world::entity one = tiling_map_make ( game, 10, 10, nullptr );
	world::placed_transform placed;

	placed.position = { 2.0, 1.0, 0.0 };
	placed.scale = { 2.0f, 2.0f, 1.0f };
	play::tiling_read ( game, one, map );
	report.expect ( play::tiling_cell_of ( map, placed, 2.5, 1.5, x, y ) && x == 0 && y == 0, "a point just inside the map's corner is in cell 0, 0" );
	report.expect ( play::tiling_cell_of ( map, placed, 9.9, 6.1, x, y ) && x == 3 && y == 2, "cells are two units wide when the map is scaled twice" );
	report.expect ( !play::tiling_cell_of ( map, placed, 1.9, 1.5, x, y ) && !play::tiling_cell_of ( map, placed, 22.5, 1.5, x, y ), "points left of the map or past its last column are in no cell" );

	const float half_turn [ 4 ] = { 0.0f, 0.0f, 0.70710678f, 0.70710678f };

	stock::bytes_copy ( &placed.rotation, half_turn, 16 );
	placed.scale = { 1.0f, 1.0f, 1.0f };
	report.expect ( play::tiling_cell_of ( map, placed, 1.5, 1.5, x, y ) && x == 0 && y == 0, "a map turned a quarter left has its first column running up from its place" );
	report.expect ( play::tiling_cell_of ( map, placed, -0.5, 4.5, x, y ) && x == 3 && y == 2, "and its rows running to the left" );

}

void tests::tiling_tests ( suite& into ) {

	into.add ( "tiling_types_match_the_sdk", tiling_types_match_the_sdk );
	into.add ( "tiling_cells_paint_and_read_back", tiling_cells_paint_and_read_back );
	into.add ( "tiling_cells_survive_a_scene_round_trip", tiling_cells_survive_a_scene_round_trip );
	into.add ( "tiling_draws_painted_cells_from_the_sheet", tiling_draws_painted_cells_from_the_sheet );
	into.add ( "tiling_draws_only_cells_in_view", tiling_draws_only_cells_in_view );
	into.add ( "tiling_finds_the_cell_under_a_point", tiling_finds_the_cell_under_a_point );

}