#include "models/cores/cores.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool models::cores_before ( stock::vector3 a, stock::vector3 b ) {

	if ( a.x != b.x )
		return a.x < b.x;

	return a.y != b.y ? a.y < b.y : a.z < b.z;

}

bool models::cores_edge_before ( const core_edge& a, const core_edge& b ) {

	if ( cores_before ( a.from, b.from ) || cores_before ( b.from, a.from ) )
		return cores_before ( a.from, b.from );

	return cores_before ( a.to, b.to );

}

bool models::cores_plane_before ( const core_plane& a, const core_plane& b ) {

	return a.at < b.at;

}

bool models::cores_line_before ( const float& a, const float& b ) {

	return a < b;

}

bool models::cores_closed ( core_state& state ) {

	state.edges.clear ( );

	for ( int32_t i = 0; i < state.corners.count ( ); i++ ) {

		stock::vector3 a = state.corners [ i ];
		stock::vector3 b = state.corners [ i % 3 == 2 ? i - 2 : i + 1 ];

		if ( cores_before ( a, b ) )
			state.edges.push ( { a, b, 1 } );
		else
			state.edges.push ( { b, a, -1 } );

	}

	stock::sort_in_place ( state.edges, cores_edge_before );

	int32_t way = 0;

	for ( int32_t i = 0; i < state.edges.count ( ); i++ ) {

		way += state.edges [ i ].way;

		if ( i + 1 < state.edges.count ( ) && !cores_edge_before ( state.edges [ i ], state.edges [ i + 1 ] ) )
			continue;

		if ( way != 0 )
			return false;

	}

	return true;

}

void models::cores_planes ( core_state& state, int32_t axis ) {

	float low = ( &state.low.x ) [ axis ];
	float high = ( &state.high.x ) [ axis ];
	float flat = ( high - low ) * CORES_FLAT;
	int32_t kept = 0;

	state.planes.clear ( );

	for ( int32_t t = 0; t + 2 < state.corners.count ( ); t += 3 ) {

		const stock::vector3* at = state.corners.data ( ) + t;
		float place = ( &at [ 0 ].x ) [ axis ];

		if ( stock::abs ( ( &at [ 1 ].x ) [ axis ] - place ) > flat || stock::abs ( ( &at [ 2 ].x ) [ axis ] - place ) > flat )
			continue;

		if ( place > low + flat && place < high - flat )
			state.planes.push ( { place, stock::length ( stock::cross ( at [ 1 ] - at [ 0 ], at [ 2 ] - at [ 0 ] ) ) } );

	}

	stock::sort_in_place ( state.planes, cores_plane_before );

	for ( int32_t i = 0; i < state.planes.count ( ); i++ ) {

		core_plane one = state.planes [ i ];

		if ( kept > 0 && one.at - state.planes [ kept - 1 ].at <= flat )
			state.planes [ kept - 1 ].area += one.area;
		else
			state.planes [ kept++ ] = one;

	}

	state.planes.cut ( kept );

}

void models::cores_lines ( core_state& state, int32_t axis ) {

	float low = ( &state.low.x ) [ axis ];
	float high = ( &state.high.x ) [ axis ];
	float step = ( high - low ) / CORES_EVEN;
	stock::list < float > lines;

	cores_planes ( state, axis );

	for ( int32_t n = 0; n < CORES_PLANES; n++ ) {

		int32_t best = -1;

		for ( int32_t i = 0; i < state.planes.count ( ); i++ )
			if ( state.planes [ i ].area > 0.0f && ( best < 0 || state.planes [ i ].area > state.planes [ best ].area ) )
				best = i;

		if ( best < 0 )
			break;

		lines.push ( state.planes [ best ].at );
		state.planes [ best ].area = 0.0f;

	}

	int32_t faces = lines.count ( );

	for ( int32_t i = 1; i < CORES_EVEN; i++ ) {

		float at = low + step * static_cast < float > ( i );
		bool close = false;

		for ( int32_t f = 0; f < faces; f++ )
			close = close || stock::abs ( lines [ f ] - at ) < step * 0.25f;

		if ( !close )
			lines.push ( at );

	}

	lines.push ( low );
	lines.push ( high );
	stock::sort_in_place ( lines, cores_line_before );
	state.cells [ axis ] = lines.count ( ) - 1;

	for ( int32_t i = 0; i < lines.count ( ); i++ )
		state.lines [ axis ] [ i ] = lines [ i ];

}

bool models::cores_apart ( const stock::vector3* corners, stock::vector3 axis, stock::vector3 half ) {

	float a = stock::dot ( corners [ 0 ], axis );
	float b = stock::dot ( corners [ 1 ], axis );
	float c = stock::dot ( corners [ 2 ], axis );
	float reach = half.x * stock::abs ( axis.x ) + half.y * stock::abs ( axis.y ) + half.z * stock::abs ( axis.z );

	return stock::min ( stock::min ( a, b ), c ) > reach || stock::max ( stock::max ( a, b ), c ) < -reach;

}

bool models::cores_touches ( const stock::vector3* corners, stock::vector3 low, stock::vector3 high ) {

	const stock::vector3 axes [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	stock::vector3 middle = ( low + high ) * 0.5f;
	stock::vector3 half = ( high - low ) * 0.5f;
	const stock::vector3 moved [ 3 ] = { corners [ 0 ] - middle, corners [ 1 ] - middle, corners [ 2 ] - middle };

	for ( const stock::vector3& axis : axes )
		if ( cores_apart ( moved, axis, half ) )
			return false;

	if ( cores_apart ( moved, stock::cross ( moved [ 1 ] - moved [ 0 ], moved [ 2 ] - moved [ 0 ] ), half ) )
		return false;

	for ( int32_t e = 0; e < 3; e++ )
		for ( const stock::vector3& axis : axes )
			if ( cores_apart ( moved, stock::cross ( axis, moved [ ( e + 1 ) % 3 ] - moved [ e ] ), half ) )
				return false;

	return true;

}

bool models::cores_clean ( const core_state& state, stock::vector3 low, stock::vector3 high ) {

	stock::vector3 wide = high - low;
	float slack = stock::min ( stock::min ( wide.x, wide.y ), wide.z ) * CORES_SLACK;
	stock::vector3 from = low + stock::vector3 { slack, slack, slack };
	stock::vector3 to = high - stock::vector3 { slack, slack, slack };

	for ( int32_t t = 0; t + 2 < state.corners.count ( ); t += 3 )
		if ( cores_touches ( state.corners.data ( ) + t, from, to ) )
			return false;

	return true;

}

stock::vector3 models::cores_corner ( const core_state& state, int32_t x, int32_t y, int32_t z ) {

	return { state.lines [ 0 ] [ x ], state.lines [ 1 ] [ y ], state.lines [ 2 ] [ z ] };

}

void models::cores_span ( const core_state& state, const stock::vector3* at, int32_t axis, int32_t& from, int32_t& to ) {

	float least = stock::min ( stock::min ( ( &at [ 0 ].x ) [ axis ], ( &at [ 1 ].x ) [ axis ] ), ( &at [ 2 ].x ) [ axis ] );
	float most = stock::max ( stock::max ( ( &at [ 0 ].x ) [ axis ], ( &at [ 1 ].x ) [ axis ] ), ( &at [ 2 ].x ) [ axis ] );

	from = 0;
	to = state.cells [ axis ] - 1;

	while ( from < to && state.lines [ axis ] [ from + 1 ] < least )
		from++;

	while ( to > from && state.lines [ axis ] [ to ] > most )
		to--;

}

void models::cores_inside ( core_state& state ) {

	const int32_t row = CORES_GRID + 1;

	state.turns.clear ( );
	state.turns.resize ( CORES_GRID * CORES_GRID * row );

	for ( int32_t t = 0; t + 2 < state.corners.count ( ); t += 3 ) {

		const stock::vector3* at = state.corners.data ( ) + t;
		int32_t from [ 3 ] = { };
		int32_t to [ 3 ] = { };

		for ( int32_t c = 1; c < 3; c++ )
			cores_span ( state, at, c, from [ c ], to [ c ] );

		for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ ) {

			for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ ) {

				float at_y = stock::lerp ( state.lines [ 1 ] [ y ], state.lines [ 1 ] [ y + 1 ], 0.4937f );
				float at_z = stock::lerp ( state.lines [ 2 ] [ z ], state.lines [ 2 ] [ z + 1 ], 0.5119f );
				float shares [ 3 ] = { };

				for ( int32_t i = 0; i < 3; i++ ) {

					const stock::vector3& a = at [ ( i + 1 ) % 3 ];
					const stock::vector3& b = at [ ( i + 2 ) % 3 ];

					shares [ i ] = ( a.y - at_y ) * ( b.z - at_z ) - ( b.y - at_y ) * ( a.z - at_z );

				}

				bool out = shares [ 0 ] > 0.0f && shares [ 1 ] > 0.0f && shares [ 2 ] > 0.0f;
				bool in = shares [ 0 ] < 0.0f && shares [ 1 ] < 0.0f && shares [ 2 ] < 0.0f;

				if ( !out && !in )
					continue;

				float across = ( shares [ 0 ] * at [ 0 ].x + shares [ 1 ] * at [ 1 ].x + shares [ 2 ] * at [ 2 ].x ) / ( shares [ 0 ] + shares [ 1 ] + shares [ 2 ] );
				int32_t* turns = state.turns.data ( ) + ( z * CORES_GRID + y ) * row;

				turns [ CORES_GRID ] += out ? 1 : -1;

				for ( int32_t x = 0; x < state.cells [ 0 ]; x++ )
					if ( ( state.lines [ 0 ] [ x ] + state.lines [ 0 ] [ x + 1 ] ) * 0.5f < across )
						turns [ x ] += out ? 1 : -1;

			}

		}

	}

	for ( int32_t z = 0; z < CORES_GRID; z++ ) {

		for ( int32_t y = 0; y < CORES_GRID; y++ ) {

			const int32_t* turns = state.turns.data ( ) + ( z * CORES_GRID + y ) * row;

			state.rows [ z ] [ y ] = 0;

			for ( int32_t x = 0; turns [ CORES_GRID ] == 0 && x < state.cells [ 0 ]; x++ )
				state.rows [ z ] [ y ] |= turns [ x ] > 0 ? 1u << x : 0u;

		}

	}

}

void models::cores_clear ( core_state& state ) {

	for ( int32_t t = 0; t + 2 < state.corners.count ( ); t += 3 ) {

		const stock::vector3* at = state.corners.data ( ) + t;
		int32_t from [ 3 ] = { };
		int32_t to [ 3 ] = { };

		for ( int32_t c = 0; c < 3; c++ )
			cores_span ( state, at, c, from [ c ], to [ c ] );

		for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ ) {

			for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ ) {

				for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

					if ( ( state.rows [ z ] [ y ] >> x & 1u ) == 0 )
						continue;

					stock::vector3 low = cores_corner ( state, x, y, z );
					stock::vector3 high = cores_corner ( state, x + 1, y + 1, z + 1 );
					stock::vector3 slack = ( high - low ) * CORES_SLACK;

					if ( cores_touches ( at, low + slack, high - slack ) )
						state.rows [ z ] [ y ] &= ~( 1u << x );

				}

			}

		}

	}

}

bool models::cores_largest ( const core_state& state, int32_t* low, int32_t* high ) {

	float best = 0.0f;

	for ( int32_t z = 0; z < state.cells [ 2 ]; z++ ) {

		uint32_t deep [ CORES_GRID ] = { };

		for ( uint32_t& row : deep )
			row = ~0u;

		for ( int32_t end_z = z; end_z < state.cells [ 2 ]; end_z++ ) {

			float along = state.lines [ 2 ] [ end_z + 1 ] - state.lines [ 2 ] [ z ];

			for ( int32_t y = 0; y < state.cells [ 1 ]; y++ )
				deep [ y ] &= state.rows [ end_z ] [ y ];

			for ( int32_t y = 0; y < state.cells [ 1 ]; y++ ) {

				uint32_t across = ~0u;

				for ( int32_t end_y = y; end_y < state.cells [ 1 ] && ( across &= deep [ end_y ] ) != 0; end_y++ ) {

					float tall = state.lines [ 1 ] [ end_y + 1 ] - state.lines [ 1 ] [ y ];
					int32_t start = -1;

					for ( int32_t x = 0; x <= state.cells [ 0 ]; x++ ) {

						bool full = x < state.cells [ 0 ] && ( across >> x & 1u ) != 0;

						if ( full && start < 0 )
							start = x;

						if ( full || start < 0 )
							continue;

						float wide = state.lines [ 0 ] [ x ] - state.lines [ 0 ] [ start ];
						float face = stock::max ( stock::max ( wide * tall, tall * along ), wide * along ) + 0.01f * ( wide * tall + tall * along + wide * along );

						if ( face > best ) {

							best = face;
							low [ 0 ] = start;
							low [ 1 ] = y;
							low [ 2 ] = z;
							high [ 0 ] = x;
							high [ 1 ] = end_y + 1;
							high [ 2 ] = end_z + 1;

						}

						start = -1;

					}

				}

			}

		}

	}

	return best > 0.0f;

}

void models::cores_grow ( const core_state& state, stock::vector3& low, stock::vector3& high ) {

	for ( int32_t side = 0; side < 6; side++ ) {

		int32_t axis = side / 2;
		bool down = side % 2 == 0;
		float reach = down ? ( &low.x ) [ axis ] - ( &state.low.x ) [ axis ] : ( &state.high.x ) [ axis ] - ( &high.x ) [ axis ];
		float kept = 0.0f;

		for ( int32_t s = 0; reach > 0.0f && s < CORES_STEPS; s++ ) {

			stock::vector3 try_low = low;
			stock::vector3 try_high = high;

			if ( down )
				( &try_low.x ) [ axis ] -= kept + reach;
			else
				( &try_high.x ) [ axis ] += kept + reach;

			if ( cores_clean ( state, try_low, try_high ) )
				kept += reach;

			reach *= 0.5f;

		}

		if ( down )
			( &low.x ) [ axis ] -= kept;
		else
			( &high.x ) [ axis ] += kept;

	}

}

void models::cores_take ( core_state& state, stock::vector3 low, stock::vector3 high ) {

	for ( int32_t z = 0; z < state.cells [ 2 ]; z++ ) {

		for ( int32_t y = 0; y < state.cells [ 1 ]; y++ ) {

			for ( int32_t x = 0; x < state.cells [ 0 ]; x++ ) {

				stock::vector3 middle = ( cores_corner ( state, x, y, z ) + cores_corner ( state, x + 1, y + 1, z + 1 ) ) * 0.5f;

				if ( middle.x > low.x && middle.x < high.x && middle.y > low.y && middle.y < high.y && middle.z > low.z && middle.z < high.z )
					state.rows [ z ] [ y ] &= ~( 1u << x );

			}

		}

	}

}

void models::cores_find ( const model& made, stock::list < model_core >& out ) {

	core_state state;

	out.clear ( );

	for ( const model_part& part : made.parts ) {

		if ( part.skin >= 0 || part.cutout > 0.0f || state.corners.count ( ) + part.index_count > CORES_TRIANGLES_MOST * 3 )
			return;

		for ( int32_t i = part.first_index; i < part.first_index + part.index_count; i++ ) {

			const float* place = made.vertices [ static_cast < int32_t > ( made.indices [ i ] ) ].position;

			state.corners.push ( { place [ 0 ], place [ 1 ], place [ 2 ] } );

		}

	}

	if ( state.corners.empty ( ) || state.corners.count ( ) % 3 != 0 || !cores_closed ( state ) )
		return;

	state.low = state.corners [ 0 ];
	state.high = state.corners [ 0 ];

	for ( const stock::vector3& corner : state.corners ) {

		state.low = { stock::min ( state.low.x, corner.x ), stock::min ( state.low.y, corner.y ), stock::min ( state.low.z, corner.z ) };
		state.high = { stock::max ( state.high.x, corner.x ), stock::max ( state.high.y, corner.y ), stock::max ( state.high.z, corner.z ) };

	}

	stock::vector3 size = state.high - state.low;
	float face = stock::max ( stock::max ( size.x * size.y, size.y * size.z ), size.x * size.z );

	if ( size.x <= 0.0f || size.y <= 0.0f || size.z <= 0.0f )
		return;

	for ( int32_t c = 0; c < 3; c++ )
		cores_lines ( state, c );

	cores_inside ( state );
	cores_clear ( state );

	while ( out.count ( ) < CORES_MOST ) {

		int32_t from [ 3 ] = { };
		int32_t to [ 3 ] = { };
		model_core core;

		if ( !cores_largest ( state, from, to ) )
			return;

		core.low = cores_corner ( state, from [ 0 ], from [ 1 ], from [ 2 ] );
		core.high = cores_corner ( state, to [ 0 ], to [ 1 ], to [ 2 ] );

		if ( !cores_clean ( state, core.low, core.high ) ) {

			for ( int32_t c = 0; c < 3; c++ )
				from [ c ] = ( from [ c ] + to [ c ] ) / 2;

			core.low = cores_corner ( state, from [ 0 ], from [ 1 ], from [ 2 ] );
			core.high = cores_corner ( state, from [ 0 ] + 1, from [ 1 ] + 1, from [ 2 ] + 1 );

		}

		cores_grow ( state, core.low, core.high );
		cores_take ( state, core.low, core.high );

		stock::vector3 wide = core.high - core.low;

		if ( !cores_clean ( state, core.low, core.high ) || stock::max ( stock::max ( wide.x * wide.y, wide.y * wide.z ), wide.x * wide.z ) < face * CORES_LEAST )
			return;

		core.margin = stock::min ( stock::min ( wide.x, wide.y ), wide.z ) * CORES_MARGIN;
		core.low = core.low + stock::vector3 { core.margin, core.margin, core.margin };
		core.high = core.high - stock::vector3 { core.margin, core.margin, core.margin };
		out.push ( core );

	}

}