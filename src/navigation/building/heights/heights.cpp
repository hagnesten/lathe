#include "navigation/building/heights/heights.h"
#include "stock/math/scalar/scalar.h"

void navigation::heights_start ( height_field& field, int32_t cell_x, int32_t cell_z, int32_t width, int32_t depth, float cell_size, float cell_height ) {

	field.cell_x = cell_x;
	field.cell_z = cell_z;
	field.width = stock::max ( width, 0 );
	field.depth = stock::max ( depth, 0 );
	field.cell_size = cell_size;
	field.cell_height = cell_height;
	field.columns.fill ( field.width * field.depth, HEIGHTS_NONE );
	field.spans.clear ( );
	field.free = HEIGHTS_NONE;

}

int32_t navigation::heights_take ( height_field& field ) {

	if ( field.free != HEIGHTS_NONE ) {

		int32_t reused = field.free;

		field.free = field.spans [ reused ].next;
		field.spans [ reused ] = height_span ( );

		return reused;

	}

	field.spans.push ( height_span ( ) );

	return field.spans.count ( ) - 1;

}

void navigation::heights_give ( height_field& field, int32_t span ) {

	field.spans [ span ].next = field.free;
	field.free = span;

}

void navigation::heights_add ( height_field& field, int32_t x, int32_t z, int32_t low, int32_t high, float top, uint8_t area, int32_t merge ) {

	if ( x < 0 || z < 0 || x >= field.width || z >= field.depth )
		return;

	int32_t column = x + z * field.width;
	int32_t made = heights_take ( field );
	height_span adding;
	int32_t before = HEIGHTS_NONE;
	int32_t at = field.columns [ column ];

	adding.low = low;
	adding.high = high;
	adding.top = top;
	adding.area = area;

	while ( at != HEIGHTS_NONE ) {

		height_span seen = field.spans [ at ];

		if ( seen.low > adding.high )
			break;

		if ( seen.high < adding.low ) {

			before = at;
			at = seen.next;

			continue;

		}

		if ( seen.low < adding.low )
			adding.low = seen.low;

		if ( seen.high > adding.high ) {

			adding.high = seen.high;
			adding.top = seen.top;

		} else if ( seen.high == adding.high ) {

			adding.top = stock::max ( adding.top, seen.top );

		}

		if ( stock::abs ( adding.high - seen.high ) <= merge )
			adding.area = stock::max ( adding.area, seen.area );

		int32_t after = seen.next;

		heights_give ( field, at );

		if ( before == HEIGHTS_NONE )
			field.columns [ column ] = after;
		else
			field.spans [ before ].next = after;

		at = after;

	}

	adding.next = at;
	field.spans [ made ] = adding;

	if ( before == HEIGHTS_NONE )
		field.columns [ column ] = made;
	else
		field.spans [ before ].next = made;

}

int32_t navigation::heights_split ( const stock::vector3* points, int32_t count, int32_t axis, float line, stock::vector3* below, int32_t& below_count, stock::vector3* above ) {

	int32_t above_count = 0;

	below_count = 0;

	auto along = [ axis ] ( stock::vector3 point ) {

		return axis == 0 ? point.x : point.z;

	};

	for ( int32_t i = 0, j = count - 1; i < count; j = i, i++ ) {

		float was = along ( points [ j ] ) - line;
		float now = along ( points [ i ] ) - line;

		if ( ( was < 0.0f && now > 0.0f ) || ( was > 0.0f && now < 0.0f ) ) {

			float amount = was / ( was - now );
			stock::vector3 cut = points [ j ] + ( points [ i ] - points [ j ] ) * amount;

			if ( below_count < HEIGHTS_CLIP_MOST )
				below [ below_count++ ] = cut;

			if ( above_count < HEIGHTS_CLIP_MOST )
				above [ above_count++ ] = cut;

		}

		if ( now <= 0.0f && below_count < HEIGHTS_CLIP_MOST )
			below [ below_count++ ] = points [ i ];

		if ( now >= 0.0f && above_count < HEIGHTS_CLIP_MOST )
			above [ above_count++ ] = points [ i ];

	}

	return above_count;

}

void navigation::heights_rasterize ( height_field& field, stock::vector3 a, stock::vector3 b, stock::vector3 c, uint8_t area, int32_t merge ) {

	float size = field.cell_size;
	stock::vector3 least = stock::min ( a, stock::min ( b, c ) );
	stock::vector3 most = stock::max ( a, stock::max ( b, c ) );
	float left = static_cast < float > ( field.cell_x ) * size;
	float right = static_cast < float > ( field.cell_x + field.width ) * size;
	float front = static_cast < float > ( field.cell_z ) * size;
	float back = static_cast < float > ( field.cell_z + field.depth ) * size;

	if ( field.width <= 0 || field.depth <= 0 || most.x < left || least.x > right || most.z < front || least.z > back )
		return;

	int32_t z_first = stock::clamp ( stock::floor_to_int32 ( least.z / size ) - field.cell_z, 0, field.depth - 1 );
	int32_t z_last = stock::clamp ( stock::floor_to_int32 ( most.z / size ) - field.cell_z, 0, field.depth - 1 );
	stock::vector3 rest [ HEIGHTS_CLIP_MOST ] = { a, b, c };
	stock::vector3 spare [ HEIGHTS_CLIP_MOST ];
	stock::vector3 row [ HEIGHTS_CLIP_MOST ];
	stock::vector3 cell [ HEIGHTS_CLIP_MOST ];
	stock::vector3 row_rest [ HEIGHTS_CLIP_MOST ];
	stock::vector3 row_spare [ HEIGHTS_CLIP_MOST ];
	int32_t rest_count = 3;
	int32_t row_count = 0;
	int32_t cell_count = 0;

	rest_count = heights_split ( rest, rest_count, 2, static_cast < float > ( field.cell_z + z_first ) * size, spare, cell_count, row_rest );

	for ( int32_t i = 0; i < rest_count; i++ )
		rest [ i ] = row_rest [ i ];

	for ( int32_t z = z_first; z <= z_last && rest_count >= 3; z++ ) {

		int32_t kept = heights_split ( rest, rest_count, 2, static_cast < float > ( field.cell_z + z + 1 ) * size, row, row_count, spare );

		for ( int32_t i = 0; i < kept; i++ )
			rest [ i ] = spare [ i ];

		rest_count = kept;

		if ( row_count < 3 )
			continue;

		float row_least = row [ 0 ].x;
		float row_most = row [ 0 ].x;

		for ( int32_t i = 1; i < row_count; i++ ) {

			row_least = stock::min ( row_least, row [ i ].x );
			row_most = stock::max ( row_most, row [ i ].x );

		}

		int32_t x_first = stock::clamp ( stock::floor_to_int32 ( row_least / size ) - field.cell_x, 0, field.width - 1 );
		int32_t x_last = stock::clamp ( stock::floor_to_int32 ( row_most / size ) - field.cell_x, 0, field.width - 1 );
		int32_t across = heights_split ( row, row_count, 0, static_cast < float > ( field.cell_x + x_first ) * size, cell, cell_count, row_rest );

		for ( int32_t x = x_first; x <= x_last && across >= 3; x++ ) {

			int32_t left_over = heights_split ( row_rest, across, 0, static_cast < float > ( field.cell_x + x + 1 ) * size, cell, cell_count, row_spare );

			for ( int32_t i = 0; i < left_over; i++ )
				row_rest [ i ] = row_spare [ i ];

			across = left_over;

			if ( cell_count < 3 )
				continue;

			float low = cell [ 0 ].y;
			float high = cell [ 0 ].y;

			for ( int32_t i = 1; i < cell_count; i++ ) {

				low = stock::min ( low, cell [ i ].y );
				high = stock::max ( high, cell [ i ].y );

			}

			int32_t bottom = stock::floor_to_int32 ( low / field.cell_height );
			int32_t summit = stock::ceil_to_int32 ( high / field.cell_height );

			if ( summit <= bottom )
				summit = bottom + 1;

			heights_add ( field, x, z, bottom, summit, ( low + high ) * 0.5f, area, merge );

		}

	}

}

uint8_t navigation::heights_area_of ( stock::vector3 a, stock::vector3 b, stock::vector3 c, float slope_cosine, uint8_t area ) {

	stock::vector3 normal = stock::cross ( b - a, c - a );
	float size = stock::length ( normal );

	return size > 0.0f && normal.y > slope_cosine * size ? area : 0;

}

void navigation::heights_low_obstacles ( height_field& field, int32_t climb ) {

	for ( int32_t column = 0; column < field.columns.count ( ); column++ ) {

		bool was_walkable = false;
		uint8_t was_area = 0;
		int32_t was_high = 0;

		for ( int32_t at = field.columns [ column ]; at != HEIGHTS_NONE; at = field.spans [ at ].next ) {

			height_span& one = field.spans [ at ];
			bool walkable = one.area != 0;

			if ( !walkable && was_walkable && stock::abs ( one.high - was_high ) <= climb )
				one.area = was_area;

			was_walkable = walkable;
			was_area = one.area;
			was_high = one.high;

		}

	}

}

void navigation::heights_ledges ( height_field& field, int32_t height, int32_t climb ) {

	const int32_t steps_x [ 4 ] = { -1, 0, 1, 0 };
	const int32_t steps_z [ 4 ] = { 0, 1, 0, -1 };

	for ( int32_t z = 0; z < field.depth; z++ ) {

		for ( int32_t x = 0; x < field.width; x++ ) {

			for ( int32_t at = field.columns [ x + z * field.width ]; at != HEIGHTS_NONE; at = field.spans [ at ].next ) {

				height_span& one = field.spans [ at ];

				if ( one.area == 0 )
					continue;

				int32_t floor = one.high;
				int32_t ceiling = one.next != HEIGHTS_NONE ? field.spans [ one.next ].low : HEIGHTS_SKY;
				int32_t drop = HEIGHTS_SKY;
				int32_t reach_low = floor;
				int32_t reach_high = floor;

				for ( int32_t d = 0; d < 4; d++ ) {

					int32_t nx = x + steps_x [ d ];
					int32_t nz = z + steps_z [ d ];

					if ( nx < 0 || nz < 0 || nx >= field.width || nz >= field.depth ) {

						drop = stock::min ( drop, -climb - 1 );

						continue;

					}

					int32_t first = field.columns [ nx + nz * field.width ];
					int32_t under = first != HEIGHTS_NONE ? field.spans [ first ].low : HEIGHTS_SKY;

					if ( stock::min ( ceiling, under ) - stock::max ( floor, HEIGHTS_GROUND ) > height )
						drop = stock::min ( drop, HEIGHTS_GROUND - floor );

					for ( int32_t other = first; other != HEIGHTS_NONE; other = field.spans [ other ].next ) {

						int32_t other_floor = field.spans [ other ].high;
						int32_t next = field.spans [ other ].next;
						int32_t other_ceiling = next != HEIGHTS_NONE ? field.spans [ next ].low : HEIGHTS_SKY;

						if ( stock::min ( ceiling, other_ceiling ) - stock::max ( floor, other_floor ) <= height )
							continue;

						drop = stock::min ( drop, other_floor - floor );

						if ( stock::abs ( other_floor - floor ) <= climb ) {

							reach_low = stock::min ( reach_low, other_floor );
							reach_high = stock::max ( reach_high, other_floor );

						}

					}

				}

				if ( drop < -climb || reach_high - reach_low > climb )
					one.area = 0;

			}

		}

	}

}

void navigation::heights_low_ceilings ( height_field& field, int32_t height ) {

	for ( int32_t column = 0; column < field.columns.count ( ); column++ ) {

		for ( int32_t at = field.columns [ column ]; at != HEIGHTS_NONE; at = field.spans [ at ].next ) {

			height_span& one = field.spans [ at ];
			int32_t ceiling = one.next != HEIGHTS_NONE ? field.spans [ one.next ].low : HEIGHTS_SKY;

			if ( ceiling - one.high < height )
				one.area = 0;

		}

	}

}

int32_t navigation::heights_count ( const height_field& field, bool walkable ) {

	int32_t total = 0;

	for ( int32_t column = 0; column < field.columns.count ( ); column++ )
		for ( int32_t at = field.columns [ column ]; at != HEIGHTS_NONE; at = field.spans [ at ].next )
			if ( !walkable || field.spans [ at ].area != 0 )
				total++;

	return total;

}