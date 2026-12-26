#include "workshop/gridding/gridding.h"
#include "sdk/lathe/lathe.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/roots/roots.h"

workshop::gridding_layout workshop::gridding_of ( const maps::map_document& map, const maps::map_layer& layer ) {

	gridding_layout made;
	double wide = layer.cell_width > 0 ? layer.cell_width : map.tile_width;
	double high = layer.cell_height > 0 ? layer.cell_height : map.tile_height;
	int32_t shifts = map.stagger_even ? 0 : 1;

	made.width = layer.width;
	made.height = layer.height;
	made.cell [ 0 ] = wide;
	made.cell [ 1 ] = high;
	made.x = layer.x * wide;
	made.y = ( static_cast < double > ( layer.y ) + layer.height ) * high;

	if ( map.orientation == "isometric" ) {

		made.grid = lathe::GRID_2D_DIAMOND;
		made.width = layer.height;
		made.height = layer.width;
		made.x = ( static_cast < double > ( layer.x ) + layer.width - layer.y - layer.height + map.height ) * wide * 0.5;
		made.y = ( static_cast < double > ( layer.x ) + layer.width + layer.y + layer.height ) * high * 0.5;

	} else if ( map.orientation == "staggered" ) {

		made.grid = lathe::GRID_2D_DIAMOND;
		made.leaning = true;
		made.columns = map.stagger_columns;
		made.shifts = shifts;
		made.first [ 0 ] = layer.x;
		made.first [ 1 ] = layer.y;
		gridding_leaned ( made );

	} else if ( map.orientation == "hexagonal" && !map.stagger_columns ) {

		double step = ( high + map.hex_side ) * 0.5;

		made.grid = lathe::GRID_2D_HEX_ROWS;
		made.pad_y = ( ( layer.y + layer.height - 1 ) & 1 ) == shifts ? 1 : 0;
		made.height += made.pad_y;
		made.cell [ 1 ] = step * 4.0 / 3.0;
		made.y = ( static_cast < double > ( layer.y ) + layer.height - 1 + made.pad_y ) * step + high;

	} else if ( map.orientation == "hexagonal" ) {

		double step = ( wide + map.hex_side ) * 0.5;

		made.grid = lathe::GRID_2D_HEX_COLUMNS;
		made.pad_x = ( layer.x & 1 ) == shifts ? 0 : 1;
		made.width += made.pad_x;
		made.cell [ 0 ] = step * 4.0 / 3.0;
		made.x = ( layer.x - made.pad_x ) * step + ( wide - made.cell [ 0 ] ) * 0.5;
		made.y += high * 0.5;

	}

	return made;

}

void workshop::gridding_lean ( const gridding_layout& from, int32_t column, int32_t row, int32_t& across, int32_t& down ) {

	int32_t c = from.first [ 0 ] + column;
	int32_t r = from.first [ 1 ] + row;
	int32_t even = from.shifts ? 0 : 1;
	int32_t shifted = ( ( from.columns ? c : r ) & 1 ) == from.shifts ? 1 : 0;
	int32_t aside = from.columns ? c + even : 2 * c + shifted;
	int32_t below = from.columns ? 2 * r + shifted : r + even;

	across = ( below + aside ) >> 1;
	down = ( below - aside ) >> 1;

}

void workshop::gridding_leaned ( gridding_layout& made ) {

	int32_t wide = made.width;
	int32_t high = made.height;
	int32_t low [ 2 ] = { 0, 0 };
	int32_t most [ 2 ] = { 0, 0 };
	bool begun = false;

	for ( int32_t row = 0; row < high; row++ ) {

		for ( int32_t column = 0; column < wide; column++ ) {

			int32_t place [ 2 ] = { };

			gridding_lean ( made, column, row, place [ 0 ], place [ 1 ] );

			for ( int32_t i = 0; i < 2; i++ ) {

				low [ i ] = begun ? stock::min ( low [ i ], place [ i ] ) : place [ i ];
				most [ i ] = begun ? stock::max ( most [ i ], place [ i ] ) : place [ i ];

			}

			begun = true;

		}

	}

	int32_t even = made.shifts ? 0 : 1;

	made.from [ 0 ] = low [ 0 ];
	made.from [ 1 ] = low [ 1 ];
	made.width = most [ 1 ] - low [ 1 ] + 1;
	made.height = most [ 0 ] - low [ 0 ] + 1;
	made.x = ( most [ 0 ] - most [ 1 ] - ( made.columns ? even : 0 ) + 1 ) * made.cell [ 0 ] * 0.5;
	made.y = ( most [ 0 ] + most [ 1 ] - ( made.columns ? 0 : even ) + 2 ) * made.cell [ 1 ] * 0.5;

}

int64_t workshop::gridding_at ( const gridding_layout& from, int32_t column, int32_t row ) {

	if ( from.leaning ) {

		int32_t across = 0;
		int32_t down = 0;

		gridding_lean ( from, column, row, across, down );

		return static_cast < int64_t > ( from.height - 1 - ( across - from.from [ 0 ] ) ) * from.width + from.width - 1 - ( down - from.from [ 1 ] );

	}

	if ( from.grid == lathe::GRID_2D_DIAMOND )
		return static_cast < int64_t > ( from.height - 1 - column ) * from.width + from.width - 1 - row;

	return static_cast < int64_t > ( from.height - 1 - row ) * from.width + column + from.pad_x;

}

void workshop::gridding_corner ( const maps::map_document& map, const maps::map_layer& layer, int32_t column, int32_t row, double& left, double& bottom ) {

	double wide = layer.cell_width > 0 ? layer.cell_width : map.tile_width;
	double high = layer.cell_height > 0 ? layer.cell_height : map.tile_height;
	int32_t shifts = map.stagger_even ? 0 : 1;
	int32_t across = layer.x + column;
	int32_t down = layer.y + row;

	left = across * wide;
	bottom = ( down + 1.0 ) * high;

	if ( map.orientation == "isometric" ) {

		left = ( static_cast < double > ( across ) - down + map.height - 1 ) * wide * 0.5;
		bottom = ( static_cast < double > ( across ) + down + 2 ) * high * 0.5;

	} else if ( !( map.orientation == "hexagonal" ) && !( map.orientation == "staggered" ) ) {

		return;

	} else if ( !map.stagger_columns ) {

		left += ( down & 1 ) == shifts ? wide * 0.5 : 0.0;
		bottom = down * ( high + map.hex_side ) * 0.5 + high;

	} else {

		left = across * ( wide + map.hex_side ) * 0.5;
		bottom += ( across & 1 ) == shifts ? high * 0.5 : 0.0;

	}

}

void workshop::gridding_project ( const maps::map_document& map, double x, double y, double& across, double& down ) {

	across = x;
	down = y;

	if ( !( map.orientation == "isometric" ) || map.tile_height <= 0 )
		return;

	across = ( x - y ) * 0.5 * map.tile_width / map.tile_height;
	down = ( x + y ) * 0.5;

}

maps::map_object workshop::gridding_object ( const maps::map_document& map, const maps::map_object& object ) {

	maps::map_object made = object;

	if ( !( map.orientation == "isometric" ) || map.tile_height <= 0 )
		return made;

	double slant = static_cast < double > ( map.tile_width ) / map.tile_height;

	gridding_project ( map, object.x, object.y, made.x, made.y );
	made.x += map.height * 0.5 * map.tile_width;

	if ( object.shape == maps::map_shape::RECTANGLE ) {

		const double ends [ 4 ] [ 2 ] = { { 0.0, 0.0 }, { object.width, 0.0 }, { object.width, object.height }, { 0.0, object.height } };

		made.shape = maps::map_shape::POLYGON;
		made.points.clear ( );

		for ( const double* end : ends )
			made.points.push ( { end [ 0 ], end [ 1 ] } );

	}

	for ( maps::map_point& point : made.points )
		gridding_project ( map, point.x, point.y, point.x, point.y );

	if ( object.shape == maps::map_shape::RECTANGLE ) {

		made.width = ( object.width + object.height ) * 0.5 * slant;
		made.height = ( object.width + object.height ) * 0.5;

	} else if ( object.shape == maps::map_shape::ELLIPSE ) {

		double middle_x = 0.0;
		double middle_y = 0.0;
		double across = stock::hypot ( object.width, object.height );

		gridding_project ( map, object.width * 0.5, object.height * 0.5, middle_x, middle_y );
		made.width = across * 0.5 * slant;
		made.height = across * 0.5;
		made.x += middle_x - made.width * 0.5;
		made.y += middle_y - made.height * 0.5;

	} else if ( object.shape == maps::map_shape::TILE )
		made.x -= object.width * 0.5;

	return made;

}