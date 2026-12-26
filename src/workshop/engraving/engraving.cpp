#include "workshop/engraving/engraving.h"
#include "workshop/tracks/tracks.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

double workshop::engraving_snap ( double value ) {

	return stock::floor ( value * ENGRAVING_GRID + 0.5 ) / ENGRAVING_GRID;

}

double workshop::engraving_across ( const engraved_edge& one, double y ) {

	if ( y <= one.low_y )
		return one.low_x;

	if ( y >= one.high_y )
		return one.high_x;

	return engraving_snap ( one.low_x + ( one.high_x - one.low_x ) * ( y - one.low_y ) / ( one.high_y - one.low_y ) );

}

void workshop::engraving_edges ( const fonts::flat& from, stock::list < engraved_edge >& out ) {

	int32_t first = 0;

	for ( int32_t end : from.ends ) {

		for ( int32_t i = first; i < end; i++ ) {

			const fonts::point& a = from.points [ i ];
			const fonts::point& b = from.points [ i + 1 < end ? i + 1 : first ];
			engraved_edge made;
			double ax = engraving_snap ( static_cast < double > ( a.x ) );
			double ay = engraving_snap ( static_cast < double > ( a.y ) );
			double bx = engraving_snap ( static_cast < double > ( b.x ) );
			double by = engraving_snap ( static_cast < double > ( b.y ) );
			bool up = by > ay;

			if ( ay == by )
				continue;

			made.low_x = up ? ax : bx;
			made.low_y = up ? ay : by;
			made.high_x = up ? bx : ax;
			made.high_y = up ? by : ay;
			made.way = up ? 1 : -1;
			out.push ( made );

		}

		first = end;

	}

}

void workshop::engraving_heights ( const stock::list < engraved_edge >& edges, stock::list < double >& out ) {

	stock::list < double > all;

	for ( int32_t i = 0; i < edges.count ( ); i++ ) {

		const engraved_edge& a = edges [ i ];

		all.push ( a.low_y );
		all.push ( a.high_y );

		for ( int32_t k = i + 1; k < edges.count ( ); k++ ) {

			const engraved_edge& b = edges [ k ];
			double low = stock::max ( a.low_y, b.low_y );
			double high = stock::min ( a.high_y, b.high_y );

			if ( low >= high )
				continue;

			double before = engraving_across ( a, low ) - engraving_across ( b, low );
			double after = engraving_across ( a, high ) - engraving_across ( b, high );

			if ( before * after < 0.0 )
				all.push ( engraving_snap ( low + ( high - low ) * before / ( before - after ) ) );

		}

	}

	stock::sort_stable ( all, [ ] ( double a, double b ) {

		return a < b;

	} );

	for ( double one : all )
		if ( out.empty ( ) || one > out.back ( ) )
			out.push ( one );

}

void workshop::engraving_spans ( const stock::list < engraved_edge >& edges, stock::list < engraved_line >& lines ) {

	struct crossing {

		double low = 0.0;
		double high = 0.0;
		int32_t way = 0;

	};

	for ( int32_t k = 0; k + 1 < lines.count ( ); k++ ) {

		stock::list < crossing > found;
		double low = lines [ k ].y;
		double high = lines [ k + 1 ].y;
		int32_t wound = 0;
		engraved_span now;

		for ( const engraved_edge& one : edges )
			if ( one.low_y <= low && one.high_y >= high )
				found.push ( crossing { engraving_across ( one, low ), engraving_across ( one, high ), one.way } );

		stock::sort_stable ( found, [ ] ( const crossing& a, const crossing& b ) {

			return a.low + a.high < b.low + b.high;

		} );

		for ( const crossing& one : found ) {

			int32_t before = wound;

			wound += one.way;

			if ( before == 0 ) {

				now.low_left = one.low;
				now.high_left = one.high;

				continue;

			}

			if ( wound != 0 )
				continue;

			now.low_right = stock::max ( now.low_left, one.low );
			now.high_right = stock::max ( now.high_left, one.high );

			if ( now.low_right <= now.low_left && now.high_right <= now.high_left )
				continue;

			stock::list < engraved_span >& spans = lines [ k ].spans;

			if ( !spans.empty ( ) && spans.back ( ).low_right == now.low_left && spans.back ( ).high_right == now.high_left ) {

				spans.back ( ).low_right = now.low_right;
				spans.back ( ).high_right = now.high_right;

				continue;

			}

			spans.push ( now );

		}

	}

}

void workshop::engraving_places ( stock::list < engraved_line >& lines, engraved_form& out ) {

	for ( int32_t k = 0; k < lines.count ( ); k++ ) {

		stock::list < double > all;
		engraved_line& line = lines [ k ];

		for ( const engraved_span& one : line.spans ) {

			all.push ( one.low_left );
			all.push ( one.low_right );

		}

		if ( k > 0 ) {

			for ( const engraved_span& one : lines [ k - 1 ].spans ) {

				all.push ( one.high_left );
				all.push ( one.high_right );

			}

		}

		stock::sort_stable ( all, [ ] ( double a, double b ) {

			return a < b;

		} );

		line.first = out.points.count ( );

		for ( double one : all ) {

			if ( !line.places.empty ( ) && one <= line.places.back ( ) )
				continue;

			engraved_point made;

			made.x = static_cast < float > ( one );
			made.y = static_cast < float > ( line.y );
			line.places.push ( one );
			out.points.push ( made );

		}

	}

}

int32_t workshop::engraving_point ( const engraved_line& line, double x ) {

	int32_t low = 0;
	int32_t high = line.places.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( line.places [ middle ] < x )
			low = middle + 1;
		else
			high = middle;

	}

	return line.first + low;

}

void workshop::engraving_side ( engraved_form& out, int32_t from, int32_t to ) {

	if ( from == to )
		return;

	engraved_side made;
	float x = out.points [ to ].x - out.points [ from ].x;
	float y = out.points [ to ].y - out.points [ from ].y;
	float length = stock::max ( stock::sqrt ( x * x + y * y ), 1.0e-9f );

	made.from = from;
	made.to = to;
	made.x = y / length;
	made.y = -x / length;
	out.points [ from ].to = out.sides.count ( );
	out.points [ to ].from = out.sides.count ( );
	out.sides.push ( made );

}

void workshop::engraving_fill ( const stock::list < engraved_line >& lines, engraved_form& out ) {

	auto corner = [ & ] ( int32_t a, int32_t b, int32_t c ) {

		out.corners.push ( a );
		out.corners.push ( b );
		out.corners.push ( c );

	};

	for ( int32_t k = 0; k + 1 < lines.count ( ); k++ ) {

		for ( const engraved_span& one : lines [ k ].spans ) {

			int32_t low = engraving_point ( lines [ k ], one.low_left );
			int32_t low_end = engraving_point ( lines [ k ], one.low_right );
			int32_t high = engraving_point ( lines [ k + 1 ], one.high_left );
			int32_t high_end = engraving_point ( lines [ k + 1 ], one.high_right );
			double low_wide = one.low_right - one.low_left;
			double high_wide = one.high_right - one.high_left;

			engraving_side ( out, high, low );
			engraving_side ( out, low_end, high_end );

			while ( low < low_end || high < high_end ) {

				double along_low = low < low_end ? ( lines [ k ].places [ low + 1 - lines [ k ].first ] - one.low_left ) / low_wide : 2.0;
				double along_high = high < high_end ? ( lines [ k + 1 ].places [ high + 1 - lines [ k + 1 ].first ] - one.high_left ) / high_wide : 2.0;

				if ( along_low <= along_high ) {

					corner ( low, low + 1, high );
					low++;

				} else {

					corner ( low, high + 1, high );
					high++;

				}

			}

		}

	}

}

void workshop::engraving_rims ( const stock::list < engraved_line >& lines, engraved_form& out ) {

	for ( int32_t k = 0; k < lines.count ( ); k++ ) {

		const engraved_line& line = lines [ k ];

		for ( int32_t i = 0; i + 1 < line.places.count ( ); i++ ) {

			double middle = ( line.places [ i ] + line.places [ i + 1 ] ) * 0.5;
			bool above = false;
			bool below = false;

			for ( const engraved_span& one : line.spans )
				above = above || ( middle > one.low_left && middle < one.low_right );

			for ( int32_t s = 0; k > 0 && s < lines [ k - 1 ].spans.count ( ); s++ )
				below = below || ( middle > lines [ k - 1 ].spans [ s ].high_left && middle < lines [ k - 1 ].spans [ s ].high_right );

			if ( below && !above )
				engraving_side ( out, line.first + i + 1, line.first + i );
			else if ( above && !below )
				engraving_side ( out, line.first + i, line.first + i + 1 );

		}

	}

}

void workshop::engraving_corners ( engraved_form& out ) {

	for ( engraved_point& one : out.points ) {

		if ( one.from < 0 || one.to < 0 )
			continue;

		const engraved_side& a = out.sides [ one.from ];
		const engraved_side& b = out.sides [ one.to ];
		float share = 1.0f / stock::max ( 1.0f + a.x * b.x + a.y * b.y, 0.05f );
		float x = ( a.x + b.x ) * share;
		float y = ( a.y + b.y ) * share;
		float length = stock::sqrt ( x * x + y * y );
		float most = length > ENGRAVING_MITER ? ENGRAVING_MITER / length : 1.0f;

		one.out_x = x * most;
		one.out_y = y * most;

	}

}

void workshop::engraving_form ( const fonts::outline& from, float scale, engraved_form& out ) {

	fonts::flat flat;
	stock::list < engraved_edge > edges;
	stock::list < double > heights;
	stock::list < engraved_line > lines;

	out = engraved_form ( );
	fonts::outline_flatten ( from, fonts::placement { scale, 0.0f, 0.0f, scale, 0.0f, 0.0f }, ENGRAVING_FINE, flat );
	engraving_edges ( flat, edges );
	engraving_heights ( edges, heights );

	for ( double y : heights )
		lines.emplace ( ).y = y;

	engraving_spans ( edges, lines );
	engraving_places ( lines, out );
	engraving_fill ( lines, out );
	engraving_rims ( lines, out );
	engraving_corners ( out );

}

void workshop::engraving_normal ( const engraved_form& form, const engraved_side& side, bool end, float& x, float& y ) {

	const engraved_point& at = form.points [ end ? side.to : side.from ];
	int32_t next = end ? at.to : at.from;

	x = side.x;
	y = side.y;

	if ( next < 0 )
		return;

	const engraved_side& other = form.sides [ next ];

	if ( other.x * side.x + other.y * side.y < ENGRAVING_SMOOTH )
		return;

	float length = stock::sqrt ( ( other.x + side.x ) * ( other.x + side.x ) + ( other.y + side.y ) * ( other.y + side.y ) );

	x = ( other.x + side.x ) / length;
	y = ( other.y + side.y ) / length;

}

void workshop::engraving_add ( const engraved_form& form, const engraved_place& where, models::model& faces, models::model& sides ) {

	float half = where.depth * 0.5f;
	float edge = stock::clamp ( where.edge, 0.0f, half * 0.98f );
	float along = 0.0f;

	auto spot = [ & ] ( int32_t point, float inside, float z ) {

		const engraved_point& one = form.points [ point ];

		return stock::vector3 { where.x + one.x * where.size - one.out_x * inside, where.y + one.y * where.size - one.out_y * inside, z };

	};

	auto quad = [ & ] ( const engraved_side& side, float inside_back, float back, float inside_front, float front, float lean ) {

		stock::vector3 corners [ 4 ] = { spot ( side.from, inside_back, back ), spot ( side.to, inside_back, back ), spot ( side.to, inside_front, front ), spot ( side.from, inside_front, front ) };
		float length = stock::length ( spot ( side.to, 0.0f, 0.0f ) - spot ( side.from, 0.0f, 0.0f ) );
		int32_t first = sides.vertices.count ( );
		const int32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( int32_t i = 0; i < 4; i++ ) {

			bool end = i == 1 || i == 2;
			float x = 0.0f;
			float y = 0.0f;

			engraving_normal ( form, side, end, x, y );
			tracks_vertex ( sides, corners [ i ], stock::normalize ( stock::vector3 { x, y, lean } ), along + ( end ? length : 0.0f ), -corners [ i ].z );

		}

		for ( int32_t i : order )
			sides.indices.push ( static_cast < uint32_t > ( first + i ) );

	};

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		int32_t first = faces.vertices.count ( );
		float way = turn == 0 ? 1.0f : -1.0f;

		for ( int32_t i = 0; i < form.points.count ( ); i++ ) {

			stock::vector3 point = spot ( i, edge, half * way );

			tracks_vertex ( faces, point, { 0.0f, 0.0f, way }, point.x * way, -point.y );

		}

		for ( int32_t i = 0; i + 2 < form.corners.count ( ); i += 3 ) {

			faces.indices.push ( static_cast < uint32_t > ( first + form.corners [ i ] ) );
			faces.indices.push ( static_cast < uint32_t > ( first + form.corners [ turn == 0 ? i + 1 : i + 2 ] ) );
			faces.indices.push ( static_cast < uint32_t > ( first + form.corners [ turn == 0 ? i + 2 : i + 1 ] ) );

		}

	}

	for ( const engraved_side& side : form.sides ) {

		quad ( side, 0.0f, edge - half, 0.0f, half - edge, 0.0f );

		if ( edge > 0.0f ) {

			quad ( side, 0.0f, half - edge, edge, half, 1.0f );
			quad ( side, edge, -half, 0.0f, edge - half, -1.0f );

		}

		along += stock::length ( spot ( side.to, 0.0f, 0.0f ) - spot ( side.from, 0.0f, 0.0f ) );

	}

}