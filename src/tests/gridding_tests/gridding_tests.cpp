#include "tests/gridding_tests/gridding_tests.h"
#include "tests/tiled_tests/tiled_tests.h"
#include "maps/tiled/tmj/tmj.h"
#include "maps/tiled/tmx/tmx.h"
#include "play/tiling/tiling.h"
#include "workshop/gridding/gridding.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::gridding_kind ( int32_t kind, maps::map_document& map ) {

	const char* names [ GRIDDING_TEST_KINDS ] = { "orthogonal", "isometric", "hexagonal", "hexagonal", "hexagonal", "hexagonal" };

	map.orientation = stock::text ( names [ kind ] );
	map.stagger_columns = kind >= 4;
	map.stagger_even = kind == 3 || kind == 5;
	map.tile_width = 28;
	map.tile_height = 32;
	map.hex_side = kind >= 2 ? 12 : 0;

}

void tests::gridding_tiled_foot ( const maps::map_document& map, int32_t column, int32_t row, double& across, double& down ) {

	double wide = map.tile_width;
	double high = map.tile_height;
	double left = column * wide;
	double top = row * high;

	if ( map.orientation == "isometric" ) {

		left = map.height * wide / 2.0 + ( column - row ) * wide / 2.0 - wide / 2.0;
		top = ( column + row ) * high / 2.0;

	} else if ( map.orientation == "hexagonal" ) {

		bool odd = ( ( map.stagger_columns ? column : row ) & 1 ) != 0;
		bool moved = odd != map.stagger_even;

		if ( map.stagger_columns ) {

			left = column * ( ( wide - map.hex_side ) / 2.0 + map.hex_side );
			top += moved ? high / 2.0 : 0.0;

		} else {

			left += moved ? wide / 2.0 : 0.0;
			top = row * ( ( high - map.hex_side ) / 2.0 + map.hex_side );

		}

	}

	across = left + wide / 2.0;
	down = top + high;

}

void tests::gridding_cells_stand_where_tiled_draws_them ( check& report ) {

	for ( int32_t kind = 0; kind < GRIDDING_TEST_KINDS; kind++ ) {

		for ( int32_t start = -3; start <= 2; start++ ) {

			maps::map_document map;
			maps::map_layer layer;
			play::tiling_map grid;
			double farthest = 0.0;
			double loose = 0.0;
			bool inside = true;

			gridding_kind ( kind, map );
			map.width = 5;
			map.height = 4;
			layer.x = start;
			layer.y = start + 1;
			layer.width = 5;
			layer.height = 3 + ( start & 1 );

			workshop::gridding_layout laid = workshop::gridding_of ( map, layer );
			stock::list < uint8_t > taken;

			grid.grid = laid.grid;
			grid.cell [ 0 ] = static_cast < float > ( laid.cell [ 0 ] );
			grid.cell [ 1 ] = static_cast < float > ( laid.cell [ 1 ] );
			taken.fill ( laid.width * laid.height, 0 );

			for ( int32_t row = 0; row < layer.height; row++ ) {

				for ( int32_t column = 0; column < layer.width; column++ ) {

					int64_t at = workshop::gridding_at ( laid, column, row );
					double across = 0.0;
					double down = 0.0;
					double lx = 0.0;
					double ly = 0.0;

					inside = inside && at >= 0 && at < taken.count ( ) && taken [ static_cast < int32_t > ( at ) ]++ == 0;

					if ( !inside )
						break;

					play::tiling_middle ( grid, static_cast < double > ( at % laid.width ), static_cast < double > ( at / laid.width ), lx, ly );
					gridding_tiled_foot ( map, layer.x + column, layer.y + row, across, down );
					farthest = stock::max ( farthest, stock::abs ( laid.x + lx - across ) + stock::abs ( laid.y - ly + laid.cell [ 1 ] * 0.5 - down ) );
					workshop::gridding_corner ( map, layer, column, row, lx, ly );
					loose = stock::max ( loose, stock::abs ( lx + map.tile_width * 0.5 - across ) + stock::abs ( ly - down ) );

				}

			}

			report.expect ( inside && farthest < 1e-4, stock::writer ( ).add ( "every cell of a map of kind " ).number ( kind ).add ( " whose layer starts at " ).number ( start ).add ( " has a place of its own, its foot where Tiled draws it: " ).real ( farthest ).take ( ).get ( ) );
			report.expect ( loose < 1e-4, stock::writer ( ).add ( "and tiles with a picture each stand there too: " ).real ( loose ).take ( ).get ( ) );

		}

	}

}

void tests::gridding_objects_follow_an_isometric_map ( check& report ) {

	maps::map_document map;
	maps::map_object box;

	gridding_kind ( 1, map );
	map.width = 4;
	map.height = 4;
	map.tile_width = 64;
	map.tile_height = 32;
	box.x = 32.0;
	box.y = 64.0;
	box.width = 64.0;
	box.height = 32.0;

	maps::map_object laid = workshop::gridding_object ( map, box );

	report.expect ( laid.x == 96.0 && laid.y == 48.0, "a point one cell along and two down lands on that cell's corner" );
	report.expect ( laid.shape == maps::map_shape::POLYGON && laid.points.count ( ) == 4 && laid.points [ 1 ].x == 64.0 && laid.points [ 1 ].y == 32.0 && laid.points [ 2 ].x == 32.0 && laid.points [ 2 ].y == 48.0 && laid.points [ 3 ].x == -32.0 && laid.points [ 3 ].y == 16.0, "a rectangle becomes the slanted shape Tiled draws" );
	report.expect ( laid.width == 96.0 && laid.height == 48.0, "with the size of the box around it" );

	box.shape = maps::map_shape::TILE;
	laid = workshop::gridding_object ( map, box );
	report.expect ( laid.x + laid.width * 0.5 == 96.0 && laid.y == 48.0, "a tile object stands with the middle of its foot on its point" );

	gridding_kind ( 0, map );
	laid = workshop::gridding_object ( map, box );
	report.expect ( laid.x == 32.0 && laid.y == 64.0 && laid.shape == maps::map_shape::TILE, "and nothing moves on an orthogonal map" );

}

void tests::gridding_map_files_keep_their_grid ( check& report ) {

	for ( int32_t kind = 0; kind < GRIDDING_TEST_KINDS; kind++ ) {

		maps::map_document sample;
		stock::text why;

		tiled_sample ( sample, false );
		gridding_kind ( kind, sample );

		stock::text files [ 2 ] = { tiled_tmx ( sample, "csv", nullptr, false ), tiled_tmj ( sample, "csv", nullptr, false ) };

		for ( int32_t json = 0; json < 2; json++ ) {

			maps::map_document read;
			bool fine = json ? maps::tmj_read ( files [ json ].get ( ), files [ json ].size ( ), read, why ) : maps::tmx_read ( files [ json ].get ( ), files [ json ].size ( ), read, why );

			report.expect ( fine && read.orientation == sample.orientation && read.hex_side == sample.hex_side && read.stagger_columns == sample.stagger_columns && read.stagger_even == sample.stagger_even, why.empty ( ) ? "a map file's grid is read as it was written" : why.get ( ) );

		}

	}

}

void tests::gridding_tests ( suite& into ) {

	into.add ( "gridding_cells_stand_where_tiled_draws_them", gridding_cells_stand_where_tiled_draws_them );
	into.add ( "gridding_objects_follow_an_isometric_map", gridding_objects_follow_an_isometric_map );
	into.add ( "gridding_map_files_keep_their_grid", gridding_map_files_keep_their_grid );

}