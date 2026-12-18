#include "navigation/building/outlines/outlines.h"
#include "navigation/building/regions/regions.h"
#include "stock/math/scalar/scalar.h"

void navigation::outlines_edges ( const open_field& field, stock::list < uint8_t >& edges ) {

	edges.fill ( field.spans.count ( ), 0 );

	for ( int32_t i = 0; i < field.spans.count ( ); i++ ) {

		const open_span& one = field.spans [ i ];

		if ( one.region == REGIONS_NONE || ( one.region & REGIONS_BORDER ) != 0 )
			continue;

		uint8_t flags = 0;

		for ( int32_t d = 0; d < 4; d++ ) {

			int32_t other = one.links [ d ];
			int32_t across = other != OPENINGS_NONE ? field.spans [ other ].region : REGIONS_NONE;

			if ( across != one.region )
				flags = static_cast < uint8_t > ( flags | ( 1 << d ) );

		}

		edges [ i ] = flags;

	}

}

void navigation::outlines_corner ( const open_field& field, int32_t span, int32_t side, int32_t& y, float& top ) {

	const open_span& own = field.spans [ span ];
	int32_t turned = ( side + 3 ) & 3;
	int32_t first = own.links [ side ];
	int32_t second = own.links [ turned ];
	int32_t corner = OPENINGS_NONE;
	float lowest = own.top;
	float highest = own.top;
	float sum = own.top;
	int32_t count = 1;

	y = own.floor;

	auto take = [ & ] ( int32_t at ) {

		if ( at == OPENINGS_NONE )
			return;

		y = stock::max ( y, field.spans [ at ].floor );
		lowest = stock::min ( lowest, field.spans [ at ].top );
		highest = stock::max ( highest, field.spans [ at ].top );
		sum += field.spans [ at ].top;
		count++;

	};

	if ( first != OPENINGS_NONE )
		corner = field.spans [ first ].links [ turned ];

	if ( corner == OPENINGS_NONE && second != OPENINGS_NONE )
		corner = field.spans [ second ].links [ side ];

	take ( first );
	take ( second );
	take ( corner );
	top = highest - lowest <= field.cell_height ? sum / static_cast < float > ( count ) : highest;

}

void navigation::outlines_walk ( const open_field& field, int32_t x, int32_t z, int32_t span, int32_t side, stock::list < uint8_t >& edges, stock::list < outline_point >& raw ) {

	const int32_t corner_x [ 4 ] = { 0, 0, 1, 1 };
	const int32_t corner_z [ 4 ] = { 0, 1, 1, 0 };
	int32_t start_span = span;
	int32_t start_side = side;

	for ( int32_t guard = 0; guard < OUTLINES_WALK_MOST; guard++ ) {

		if ( ( edges [ span ] & ( 1 << side ) ) != 0 ) {

			outline_point made;
			int32_t other = field.spans [ span ].links [ side ];

			made.x = x + corner_x [ side ];
			made.z = z + corner_z [ side ];
			made.across = other != OPENINGS_NONE ? field.spans [ other ].region : REGIONS_NONE;
			outlines_corner ( field, span, side, made.y, made.top );
			raw.push ( made );
			edges [ span ] = static_cast < uint8_t > ( edges [ span ] & ~( 1 << side ) );
			side = ( side + 1 ) & 3;

		} else {

			int32_t other = field.spans [ span ].links [ side ];

			if ( other == OPENINGS_NONE )
				return;

			x += openings_step_x [ side ];
			z += openings_step_z [ side ];
			span = other;
			side = ( side + 3 ) & 3;

		}

		if ( span == start_span && side == start_side )
			return;

	}

}

float navigation::outlines_deviation ( const outline_point& point, const outline_point& from, const outline_point& to ) {

	float ax = static_cast < float > ( to.x - from.x );
	float az = static_cast < float > ( to.z - from.z );
	float px = static_cast < float > ( point.x - from.x );
	float pz = static_cast < float > ( point.z - from.z );
	float length = ax * ax + az * az;
	float along = length > 0.0f ? stock::clamp ( ( px * ax + pz * az ) / length, 0.0f, 1.0f ) : 0.0f;
	float dx = px - ax * along;
	float dz = pz - az * along;

	return dx * dx + dz * dz;

}

void navigation::outlines_simplify ( const stock::list < outline_point >& raw, float edge_error, int32_t edge_length, stock::list < outline_point >& out ) {

	int32_t count = raw.count ( );

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t before = ( i + count - 1 ) % count;

		if ( raw [ i ].across != raw [ before ].across ) {

			outline_point kept = raw [ i ];

			kept.raw = i;
			out.push ( kept );

		}

	}

	if ( out.empty ( ) ) {

		int32_t lower = 0;
		int32_t upper = 0;

		for ( int32_t i = 1; i < count; i++ ) {

			if ( raw [ i ].x < raw [ lower ].x || ( raw [ i ].x == raw [ lower ].x && raw [ i ].z < raw [ lower ].z ) )
				lower = i;

			if ( raw [ i ].x > raw [ upper ].x || ( raw [ i ].x == raw [ upper ].x && raw [ i ].z > raw [ upper ].z ) )
				upper = i;

		}

		outline_point first = raw [ stock::min ( lower, upper ) ];
		outline_point second = raw [ stock::max ( lower, upper ) ];

		first.raw = stock::min ( lower, upper );
		second.raw = stock::max ( lower, upper );
		out.push ( first );

		if ( second.raw != first.raw )
			out.push ( second );

	}

	float error = edge_error * edge_error;

	for ( int32_t i = 0; i < out.count ( ); ) {

		int32_t from = out [ i ].raw;
		int32_t to = out [ ( i + 1 ) % out.count ( ) ].raw;
		int32_t best = -1;
		float most = error;

		if ( raw [ from ].across == REGIONS_NONE ) {

			for ( int32_t k = ( from + 1 ) % count; k != to; k = ( k + 1 ) % count ) {

				float deviation = outlines_deviation ( raw [ k ], raw [ from ], raw [ to ] );

				if ( deviation > most ) {

					most = deviation;
					best = k;

				}

			}

		}

		if ( best < 0 ) {

			i++;

			continue;

		}

		outline_point added = raw [ best ];

		added.raw = best;
		out.insert ( i + 1, added );

	}

	for ( int32_t i = 0; edge_length > 0 && i < out.count ( ); ) {

		int32_t from = out [ i ].raw;
		int32_t to = out [ ( i + 1 ) % out.count ( ) ].raw;
		int32_t dx = raw [ to ].x - raw [ from ].x;
		int32_t dz = raw [ to ].z - raw [ from ].z;
		int32_t steps = ( to - from + count ) % count;

		if ( raw [ from ].across == REGIONS_NONE && dx * dx + dz * dz > edge_length * edge_length && steps > 1 ) {

			int32_t middle = ( from + steps / 2 ) % count;
			outline_point added = raw [ middle ];

			added.raw = middle;
			out.insert ( i + 1, added );

			continue;

		}

		i++;

	}

	for ( int32_t i = 0; i < out.count ( ) && out.count ( ) > 1; ) {

		const outline_point& next = out [ ( i + 1 ) % out.count ( ) ];

		if ( out [ i ].x == next.x && out [ i ].z == next.z )
			out.remove ( ( i + 1 ) % out.count ( ) );
		else
			i++;

	}

}

int64_t navigation::outlines_area ( const stock::list < outline_point >& points ) {

	int64_t area = 0;

	for ( int32_t i = 0, j = points.count ( ) - 1; i < points.count ( ); j = i, i++ )
		area += static_cast < int64_t > ( points [ j ].x ) * points [ i ].z - static_cast < int64_t > ( points [ i ].x ) * points [ j ].z;

	return area;

}

void navigation::outlines_build ( const open_field& field, int32_t region_count, float edge_error, int32_t edge_length, stock::list < outline >& out ) {

	stock::list < uint8_t > edges;
	stock::list < int32_t > made_for;
	stock::list < outline_point > raw;

	out.clear ( );
	outlines_edges ( field, edges );
	made_for.fill ( stock::max ( region_count, 1 ), -1 );

	for ( int32_t z = 0; z < field.depth; z++ ) {

		for ( int32_t x = 0; x < field.width; x++ ) {

			int32_t column = x + z * field.width;

			for ( int32_t i = field.firsts [ column ]; i < field.firsts [ column ] + field.counts [ column ]; i++ ) {

				if ( edges [ i ] == 0 )
					continue;

				int32_t side = 0;

				while ( ( edges [ i ] & ( 1 << side ) ) == 0 )
					side++;

				raw.clear ( );
				outlines_walk ( field, x, z, i, side, edges, raw );

				int32_t region = field.spans [ i ].region;

				if ( raw.count ( ) < 3 || region <= 0 || region >= made_for.count ( ) )
					continue;

				outline shaped;

				shaped.region = region;
				shaped.area = field.spans [ i ].area;
				outlines_simplify ( raw, edge_error, edge_length, shaped.points );

				if ( shaped.points.count ( ) < 3 )
					continue;

				int64_t size = stock::abs ( outlines_area ( shaped.points ) );

				if ( size == 0 )
					continue;

				if ( made_for [ region ] < 0 ) {

					made_for [ region ] = out.count ( );
					out.push ( stock::move ( shaped ) );

				} else if ( size > stock::abs ( outlines_area ( out [ made_for [ region ] ].points ) ) ) {

					out [ made_for [ region ] ] = stock::move ( shaped );

				}

			}

		}

	}

}