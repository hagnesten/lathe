#include "navigation/building/openings/openings.h"
#include "stock/math/scalar/scalar.h"

constinit const int32_t navigation::openings_step_x [ 4 ] = { -1, 0, 1, 0 };

constinit const int32_t navigation::openings_step_z [ 4 ] = { 0, 1, 0, -1 };

void navigation::openings_build ( const height_field& heights, int32_t height, int32_t climb, int32_t border, open_field& out ) {

	out.cell_x = heights.cell_x;
	out.cell_z = heights.cell_z;
	out.width = heights.width;
	out.depth = heights.depth;
	out.border = border;
	out.cell_size = heights.cell_size;
	out.cell_height = heights.cell_height;
	out.firsts.fill ( heights.width * heights.depth, 0 );
	out.counts.fill ( heights.width * heights.depth, 0 );
	out.spans.clear ( );

	for ( int32_t column = 0; column < heights.columns.count ( ); column++ ) {

		out.firsts [ column ] = out.spans.count ( );

		for ( int32_t at = heights.columns [ column ]; at != HEIGHTS_NONE; at = heights.spans [ at ].next ) {

			const height_span& one = heights.spans [ at ];

			if ( one.area == 0 )
				continue;

			open_span made;

			made.floor = one.high;
			made.ceiling = one.next != HEIGHTS_NONE ? heights.spans [ one.next ].low : HEIGHTS_SKY;
			made.top = one.top;
			made.area = one.area;
			out.spans.push ( made );

		}

		out.counts [ column ] = out.spans.count ( ) - out.firsts [ column ];

	}

	for ( int32_t z = 0; z < out.depth; z++ ) {

		for ( int32_t x = 0; x < out.width; x++ ) {

			int32_t column = x + z * out.width;

			for ( int32_t i = out.firsts [ column ]; i < out.firsts [ column ] + out.counts [ column ]; i++ ) {

				open_span& one = out.spans [ i ];

				for ( int32_t d = 0; d < 4; d++ ) {

					int32_t nx = x + openings_step_x [ d ];
					int32_t nz = z + openings_step_z [ d ];

					if ( nx < 0 || nz < 0 || nx >= out.width || nz >= out.depth )
						continue;

					int32_t other = nx + nz * out.width;

					for ( int32_t j = out.firsts [ other ]; j < out.firsts [ other ] + out.counts [ other ]; j++ ) {

						const open_span& next = out.spans [ j ];
						int32_t low = stock::max ( one.floor, next.floor );
						int32_t high = stock::min ( one.ceiling, next.ceiling );

						if ( high - low >= height && stock::abs ( next.floor - one.floor ) <= climb ) {

							one.links [ d ] = j;

							break;

						}

					}

				}

			}

		}

	}

}

void navigation::openings_erode ( open_field& field, int32_t radius ) {

	stock::list < open_span >& spans = field.spans;

	for ( open_span& one : spans ) {

		int32_t open = 0;

		for ( int32_t d = 0; d < 4; d++ )
			if ( one.links [ d ] != OPENINGS_NONE && spans [ one.links [ d ] ].area != 0 )
				open++;

		one.distance = one.area == 0 || open < 4 ? 0 : OPENINGS_FAR;

	}

	auto reach = [ & ] ( open_span& one, int32_t first, int32_t second ) {

		int32_t ahead = one.links [ first ];

		if ( ahead == OPENINGS_NONE )
			return;

		one.distance = static_cast < uint16_t > ( stock::min ( static_cast < int32_t > ( one.distance ), spans [ ahead ].distance + 2 ) );

		int32_t corner = spans [ ahead ].links [ second ];

		if ( corner != OPENINGS_NONE )
			one.distance = static_cast < uint16_t > ( stock::min ( static_cast < int32_t > ( one.distance ), spans [ corner ].distance + 3 ) );

	};

	for ( int32_t z = 0; z < field.depth; z++ ) {

		for ( int32_t x = 0; x < field.width; x++ ) {

			int32_t column = x + z * field.width;

			for ( int32_t i = field.firsts [ column ]; i < field.firsts [ column ] + field.counts [ column ]; i++ ) {

				reach ( spans [ i ], 0, 3 );
				reach ( spans [ i ], 3, 2 );

			}

		}

	}

	for ( int32_t z = field.depth - 1; z >= 0; z-- ) {

		for ( int32_t x = field.width - 1; x >= 0; x-- ) {

			int32_t column = x + z * field.width;

			for ( int32_t i = field.firsts [ column ] + field.counts [ column ] - 1; i >= field.firsts [ column ]; i-- ) {

				reach ( spans [ i ], 2, 1 );
				reach ( spans [ i ], 1, 0 );

			}

		}

	}

	int32_t least = radius * 2;

	for ( open_span& one : spans )
		if ( one.distance < least )
			one.area = 0;

}

void navigation::openings_mark ( open_field& field, const volume& one ) {

	float size = field.cell_size;
	int32_t x_first = stock::max ( stock::floor_to_int32 ( one.box.least.x / size ) - field.cell_x, 0 );
	int32_t x_last = stock::min ( stock::floor_to_int32 ( one.box.most.x / size ) - field.cell_x, field.width - 1 );
	int32_t z_first = stock::max ( stock::floor_to_int32 ( one.box.least.z / size ) - field.cell_z, 0 );
	int32_t z_last = stock::min ( stock::floor_to_int32 ( one.box.most.z / size ) - field.cell_z, field.depth - 1 );

	for ( int32_t z = z_first; z <= z_last; z++ ) {

		for ( int32_t x = x_first; x <= x_last; x++ ) {

			int32_t column = x + z * field.width;
			stock::vector3 middle = { ( static_cast < float > ( field.cell_x + x ) + 0.5f ) * size, 0.0f, ( static_cast < float > ( field.cell_z + z ) + 0.5f ) * size };

			for ( int32_t i = field.firsts [ column ]; i < field.firsts [ column ] + field.counts [ column ]; i++ ) {

				open_span& span = field.spans [ i ];

				middle.y = span.top;

				if ( span.area != 0 && sources_inside ( one, middle ) )
					span.area = one.area;

			}

		}

	}

}

int32_t navigation::openings_walkable ( const open_field& field ) {

	int32_t total = 0;

	for ( const open_span& one : field.spans )
		if ( one.area != 0 )
			total++;

	return total;

}