#include "models/draco/faces/faces.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

int32_t models::draco_next ( int32_t corner ) {

	return corner < 0 ? -1 : corner % 3 == 2 ? corner - 2 : corner + 1;

}

int32_t models::draco_previous ( int32_t corner ) {

	return corner < 0 ? -1 : corner % 3 == 0 ? corner + 2 : corner - 1;

}

int32_t models::draco_faces::across ( const draco_table& table, int32_t corner ) const {

	return corner < 0 || ( !table.edges.empty ( ) && table.edges [ corner ] ) ? -1 : opposites [ corner ];

}

int32_t models::draco_faces::swing_left ( const draco_table& table, int32_t corner ) const {

	return draco_next ( across ( table, draco_next ( corner ) ) );

}

int32_t models::draco_faces::swing_right ( const draco_table& table, int32_t corner ) const {

	return draco_previous ( across ( table, draco_previous ( corner ) ) );

}

bool models::draco_listed ( draco_bytes& in, int32_t faces_most, int32_t points_most, draco_faces& out ) {

	stock::list < uint32_t > symbols;

	out.faces = in.count ( faces_most );
	out.points = in.count ( points_most );

	int32_t way = in.byte ( );
	int32_t corners = out.faces * 3;
	uint32_t last = 0;

	if ( in.broken || way > 1 || ( way == 0 && !draco_symbols ( in, corners, 1, symbols ) ) )
		return false;

	for ( int32_t i = 0; i < corners && !in.broken; i++ ) {

		uint32_t index = 0;

		if ( way == 0 ) {

			uint32_t apart = symbols [ i ] >> 1;

			last = ( symbols [ i ] & 1 ) != 0 ? last - apart : last + apart;
			index = last;

		} else if ( out.points < 256 ) {

			index = in.byte ( );

		} else if ( out.points < 65536 ) {

			index = in.byte ( );
			index |= static_cast < uint32_t > ( in.byte ( ) ) << 8;

		} else {

			index = out.points < ( 1 << 21 ) ? static_cast < uint32_t > ( in.count ( points_most ) ) : in.word ( );

		}

		if ( index >= static_cast < uint32_t > ( out.points ) )
			return false;

		out.point_of.push ( static_cast < int32_t > ( index ) );

	}

	return !in.broken;

}

bool models::draco_split_list ( draco_bytes& in, draco_walk& walk ) {

	int32_t count = in.count ( walk.symbols );
	int64_t last = 0;

	for ( int32_t i = 0; i < count && !in.broken; i++ ) {

		draco_split made;
		int64_t source = last + in.count ( walk.symbols );
		int64_t split = source - in.count ( walk.symbols );

		if ( source >= walk.symbols || split < 0 )
			return false;

		made.source = static_cast < int32_t > ( source );
		made.split = static_cast < int32_t > ( split );
		walk.splits.push ( made );
		last = source;

	}

	draco_bits bits;

	bits.from = in;

	for ( draco_split& one : walk.splits )
		one.right = bits.take ( 1 ) != 0;

	in = bits.from;

	return !in.broken;

}

bool models::draco_woven ( draco_bytes& in, int32_t faces_most, draco_faces& out ) {

	draco_walk walk;
	stock::list < draco_flags > flags;

	walk.made = &out;
	walk.way = in.byte ( );

	int64_t vertices = in.count ( static_cast < int64_t > ( faces_most ) * 3 );

	out.faces = in.count ( faces_most );

	int32_t parts = in.byte ( );

	walk.symbols = in.count ( out.faces );
	vertices += in.count ( walk.symbols );

	int32_t corners = out.faces * 3;

	if ( in.broken || ( walk.way != DRACO_STANDARD && walk.way != DRACO_VALENCE ) || vertices > static_cast < int64_t > ( corners ) + walk.symbols || static_cast < int64_t > ( parts ) * corners > DRACO_SEAMS_MOST || !draco_split_list ( in, walk ) )
		return false;

	if ( walk.way == DRACO_STANDARD )
		walk.bits.from = in.part ( in.number ( ) );

	if ( in.broken || !draco_flags_open ( in, walk.starts ) )
		return false;

	for ( int32_t p = 0; p < parts; p++ ) {

		draco_flags one;

		if ( !draco_flags_open ( in, one ) )
			return false;

		flags.push ( one );

	}

	if ( walk.way == DRACO_VALENCE ) {

		walk.valences.fill ( static_cast < int32_t > ( vertices ), 0 );

		for ( int32_t c = 0; c < DRACO_CONTEXTS; c++ ) {

			stock::list < uint32_t > made;
			int32_t count = in.count ( walk.symbols );

			if ( in.broken || ( count > 0 && !draco_symbols ( in, count, 1, made ) ) )
				return false;

			walk.contexts.push ( stock::move ( made ) );

		}

	}

	out.opposites.fill ( corners, -1 );
	out.base.vertex_of.fill ( corners, -1 );
	out.base.corner_of.fill ( static_cast < int32_t > ( vertices ), -1 );
	out.open.fill ( static_cast < int32_t > ( vertices ), 1 );
	walk.waiting.fill ( walk.symbols, -1 );

	for ( int32_t i = 0; i < walk.symbols; i++ )
		if ( !walk.step ( walk.symbol ( ) ) || walk.bits.from.broken )
			return false;

	if ( !walk.close ( ) )
		return false;

	for ( int32_t v = 0; v < out.base.corner_of.count ( ); v++ ) {

		int32_t first = out.base.corner_of [ v ];
		int32_t at = first;

		if ( first < 0 || !out.open [ v ] )
			continue;

		for ( int32_t left = out.swing_left ( out.base, first ); left >= 0; left = out.swing_left ( out.base, left ) ) {

			if ( left == first || ++walk.steps > static_cast < int64_t > ( corners ) * DRACO_STEPS )
				return false;

			at = left;

		}

		out.base.corner_of [ v ] = at;

	}

	for ( int32_t p = 0; p < parts; p++ )
		out.parts.push ( draco_table ( ) );

	draco_seams ( out, flags );

	for ( draco_table& table : out.parts )
		if ( !draco_part_table ( out, table ) )
			return false;

	return draco_points ( out );

}

int32_t models::draco_walk::symbol ( ) {

	if ( way == DRACO_STANDARD ) {

		uint32_t low = bits.take ( 1 );

		return static_cast < int32_t > ( low == 0 ? 0 : low | bits.take ( 2 ) << 1 );

	}

	const int32_t meant [ 5 ] = { DRACO_CUT, DRACO_SPLIT, DRACO_LEFT, DRACO_RIGHT, DRACO_END };

	if ( context < 0 )
		return DRACO_END;

	if ( contexts [ context ].empty ( ) )
		return -1;

	uint32_t one = contexts [ context ].back ( );

	contexts [ context ].pop ( );

	return one < 5 ? meant [ one ] : -1;

}

int32_t models::draco_walk::rim ( int32_t corner, bool back ) {

	int32_t at = back ? draco_previous ( corner ) : draco_next ( corner );
	int64_t most = static_cast < int64_t > ( made->opposites.count ( ) ) * DRACO_STEPS;

	while ( made->opposites [ at ] >= 0 ) {

		if ( ++steps > most )
			return -1;

		at = back ? draco_previous ( made->opposites [ at ] ) : draco_next ( made->opposites [ at ] );

	}

	return at;

}

bool models::draco_walk::join ( int32_t a, int32_t b ) {

	if ( a == b || made->opposites [ a ] >= 0 || made->opposites [ b ] >= 0 )
		return false;

	made->opposites [ a ] = b;
	made->opposites [ b ] = a;

	return true;

}

bool models::draco_walk::face ( int32_t vertex, int32_t next, int32_t previous ) {

	const int32_t row [ 3 ] = { vertex, next, previous };

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( row [ k ] < 0 || row [ k ] >= made->base.corner_of.count ( ) || row [ k ] == row [ ( k + 1 ) % 3 ] )
			return false;

		made->base.vertex_of [ done * 3 + k ] = row [ k ];
		made->base.corner_of [ row [ k ] ] = done * 3 + k;

	}

	done++;

	return true;

}

bool models::draco_walk::merge ( int32_t from, int32_t into, int32_t corner ) {

	int64_t most = static_cast < int64_t > ( made->opposites.count ( ) ) * DRACO_STEPS;

	for ( int32_t at = corner; at >= 0; at = made->swing_left ( made->base, at ) ) {

		if ( made->base.vertex_of [ at ] != from || ++steps > most )
			return false;

		made->base.vertex_of [ at ] = into;

	}

	made->base.corner_of [ from ] = -1;

	return true;

}

bool models::draco_walk::step ( int32_t symbol ) {

	stock::list < int32_t >& vertex_of = made->base.vertex_of;
	int32_t corner = done * 3;
	int32_t id = done;
	int32_t row [ 3 ] = { -1, -1, -1 };
	int32_t grown [ 3 ] = { 0, 1, 1 };

	if ( done >= made->faces || symbol < 0 || ( symbol != DRACO_END && active.empty ( ) ) )
		return false;

	int32_t a = symbol == DRACO_END ? -1 : active.back ( );

	if ( symbol == DRACO_CUT ) {

		int32_t b = rim ( a, true );

		if ( b < 0 || a == b || !join ( a, corner + 1 ) || !join ( b, corner + 2 ) )
			return false;

		row [ 0 ] = vertex_of [ draco_next ( a ) ];
		row [ 1 ] = vertex_of [ draco_next ( b ) ];
		row [ 2 ] = vertex_of [ draco_previous ( a ) ];
		made->open [ row [ 0 ] ] = 0;

	} else if ( symbol == DRACO_SPLIT ) {

		int32_t b = a;

		active.pop ( );

		if ( waiting [ id ] >= 0 )
			active.push ( waiting [ id ] );

		if ( active.empty ( ) )
			return false;

		a = active.back ( );

		if ( a == b || !join ( a, corner + 2 ) || !join ( b, corner + 1 ) )
			return false;

		int32_t gone = vertex_of [ draco_next ( b ) ];

		row [ 0 ] = vertex_of [ draco_previous ( a ) ];
		row [ 1 ] = vertex_of [ draco_next ( a ) ];
		row [ 2 ] = vertex_of [ draco_previous ( b ) ];

		if ( gone == row [ 0 ] || !merge ( gone, row [ 0 ], draco_next ( b ) ) )
			return false;

		if ( way == DRACO_VALENCE )
			valences [ row [ 0 ] ] += valences [ gone ];

	} else if ( symbol == DRACO_RIGHT ) {

		if ( !join ( a, corner + 2 ) )
			return false;

		row [ 0 ] = vertex_of [ draco_previous ( a ) ];
		row [ 1 ] = vertex_of [ draco_next ( a ) ];
		row [ 2 ] = vertices++;
		grown [ 0 ] = 1;
		grown [ 2 ] = 2;

	} else if ( symbol == DRACO_LEFT ) {

		if ( !join ( a, corner + 1 ) )
			return false;

		row [ 0 ] = vertex_of [ draco_next ( a ) ];
		row [ 1 ] = vertices++;
		row [ 2 ] = vertex_of [ draco_previous ( a ) ];
		grown [ 0 ] = 1;
		grown [ 1 ] = 2;

	} else {

		for ( int32_t k = 0; k < 3; k++ ) {

			row [ k ] = vertices++;
			grown [ k ] = 2;

		}

	}

	if ( !face ( row [ 0 ], row [ 1 ], row [ 2 ] ) )
		return false;

	if ( symbol == DRACO_END )
		active.push ( corner );
	else
		active.back ( ) = corner;

	if ( way == DRACO_VALENCE ) {

		for ( int32_t k = 0; k < 3; k++ )
			valences [ row [ k ] ] += grown [ k ];

		context = stock::clamp ( valences [ row [ 1 ] ], DRACO_VALENCE_LEAST, DRACO_VALENCE_MOST ) - DRACO_VALENCE_LEAST;

	}

	while ( symbol != DRACO_CUT && symbol != DRACO_SPLIT && !splits.empty ( ) && splits.back ( ).source == symbols - id - 1 ) {

		draco_split one = splits.back ( );
		int32_t later = symbols - one.split - 1;

		splits.pop ( );
		waiting [ later ] = one.right ? draco_next ( corner ) : draco_previous ( corner );

	}

	return true;

}

bool models::draco_walk::close ( ) {

	stock::list < int32_t >& vertex_of = made->base.vertex_of;

	while ( !active.empty ( ) ) {

		int32_t a = active.back ( );

		active.pop ( );

		if ( !starts.take ( ) )
			continue;

		int32_t b = rim ( a, true );
		int32_t c = rim ( a, false );
		int32_t corner = done * 3;

		if ( done >= made->faces || b < 0 || c < 0 || a == b || b == c || a == c || !join ( corner, a ) || !join ( corner + 1, b ) || !join ( corner + 2, c ) )
			return false;

		int32_t row [ 3 ] = { vertex_of [ draco_next ( b ) ], vertex_of [ draco_next ( c ) ], vertex_of [ draco_next ( a ) ] };

		if ( !face ( row [ 0 ], row [ 1 ], row [ 2 ] ) )
			return false;

		for ( int32_t vertex : row )
			made->open [ vertex ] = 0;

	}

	return done == made->faces;

}

void models::draco_seams ( draco_faces& made, stock::list < draco_flags >& flags ) {

	int32_t corners = made.faces * 3;

	for ( draco_table& table : made.parts ) {

		table.edges.fill ( corners, 0 );
		table.seams.fill ( made.base.corner_of.count ( ), 0 );

	}

	for ( int32_t c = 0; c < corners; c++ ) {

		int32_t other = made.opposites [ c ];

		if ( other >= 0 && other < c )
			continue;

		for ( int32_t p = 0; p < made.parts.count ( ); p++ ) {

			draco_table& table = made.parts [ p ];

			if ( other >= 0 && !flags [ p ].take ( ) )
				continue;

			const int32_t sides [ 2 ] = { c, other };

			for ( int32_t side : sides ) {

				if ( side < 0 )
					continue;

				table.edges [ side ] = 1;
				table.seams [ made.base.vertex_of [ draco_next ( side ) ] ] = 1;
				table.seams [ made.base.vertex_of [ draco_previous ( side ) ] ] = 1;

			}

		}

	}

}

bool models::draco_part_table ( const draco_faces& made, draco_table& table ) {

	table.vertex_of.fill ( made.faces * 3, -1 );

	for ( int32_t v = 0; v < made.base.corner_of.count ( ); v++ ) {

		int32_t first = made.base.corner_of [ v ];

		if ( first < 0 )
			continue;

		if ( table.seams [ v ] )
			for ( int32_t left = made.swing_left ( table, first ); left >= 0; left = made.swing_left ( table, left ) ) {

				if ( left == made.base.corner_of [ v ] )
					return false;

				first = left;

			}

		int32_t id = table.corner_of.count ( );

		table.vertex_of [ first ] = id;
		table.corner_of.push ( first );

		for ( int32_t at = made.swing_right ( made.base, first ); at >= 0 && at != first; at = made.swing_right ( made.base, at ) ) {

			if ( table.vertex_of [ at ] >= 0 )
				return false;

			if ( table.edges [ draco_next ( at ) ] ) {

				id = table.corner_of.count ( );
				table.corner_of.push ( at );

			}

			table.vertex_of [ at ] = id;

		}

	}

	return table.vertex_of.find ( -1 ) < 0;

}

bool models::draco_points ( draco_faces& made ) {

	made.point_of.fill ( made.faces * 3, -1 );

	for ( int32_t v = 0; v < made.base.corner_of.count ( ); v++ ) {

		int32_t first = made.base.corner_of [ v ];
		int32_t start = first;

		if ( first < 0 )
			continue;

		for ( int32_t p = 0; !made.open [ v ] && start == first && p < made.parts.count ( ); p++ ) {

			const draco_table& table = made.parts [ p ];

			for ( int32_t at = table.seams [ v ] ? made.swing_right ( made.base, first ) : first; at >= 0 && at != first; at = made.swing_right ( made.base, at ) )
				if ( table.vertex_of [ at ] != table.vertex_of [ first ] ) {

					start = at;

					break;

				}

		}

		int32_t before = start;

		made.point_of [ start ] = made.points++;

		for ( int32_t at = made.swing_right ( made.base, start ); at >= 0 && at != start; at = made.swing_right ( made.base, at ) ) {

			bool apart = false;

			if ( made.point_of [ at ] >= 0 )
				return false;

			for ( const draco_table& table : made.parts )
				apart = apart || table.vertex_of [ at ] != table.vertex_of [ before ];

			made.point_of [ at ] = apart ? made.points++ : made.point_of [ before ];
			before = at;

		}

	}

	return made.point_of.find ( -1 ) < 0;

}