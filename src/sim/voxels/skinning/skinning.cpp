#include "sim/voxels/skinning/skinning.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"

uint32_t sim::skinning_shown ( const chunk_grid& of, const int32_t* cell, int32_t axis, int32_t side ) {

	uint32_t kind = chunks_kind ( of, cell [ 0 ], cell [ 1 ], cell [ 2 ] );
	int32_t near [ 3 ] = { cell [ 0 ], cell [ 1 ], cell [ 2 ] };

	near [ axis ] += side;

	return kind && !chunks_kind ( of, near [ 0 ], near [ 1 ], near [ 2 ] ) ? kind : 0;

}

void sim::skinning_chunk ( const chunk_grid& of, int32_t slot, stock::list < skin_quad >& out ) {

	const int32_t base [ 3 ] = {

		slot % of.head->across * CHUNKS_SIDE,
		slot / of.head->across / of.head->deep * CHUNKS_SIDE,
		slot / of.head->across % of.head->deep * CHUNKS_SIDE

	};

	if ( !chunks_solid ( of, slot ) )
		return;

	for ( int32_t face = 0; face < 6 * CHUNKS_SIDE; face++ ) {

		uint8_t shown [ CHUNKS_SIDE ] [ CHUNKS_SIDE ] = { };
		int32_t axis = face / CHUNKS_SIDE / 2;
		int32_t side = face / CHUNKS_SIDE % 2 ? 1 : -1;
		int32_t across = ( axis + 1 ) % 3;
		int32_t along = ( axis + 2 ) % 3;
		int32_t cell [ 3 ] = { base [ 0 ], base [ 1 ], base [ 2 ] };

		cell [ axis ] += face % CHUNKS_SIDE;

		if ( !chunks_stored ( of, slot ) && face % CHUNKS_SIDE != ( side > 0 ? CHUNKS_SIDE - 1 : 0 ) )
			continue;

		for ( int32_t v = 0; v < CHUNKS_SIDE; v++ ) {

			for ( int32_t u = 0; u < CHUNKS_SIDE; u++ ) {

				cell [ across ] = base [ across ] + u;
				cell [ along ] = base [ along ] + v;
				shown [ v ] [ u ] = static_cast < uint8_t > ( skinning_shown ( of, cell, axis, side ) );

			}

		}

		for ( int32_t v = 0; v < CHUNKS_SIDE; v++ ) {

			for ( int32_t u = 0; u < CHUNKS_SIDE; u++ ) {

				uint8_t kind = shown [ v ] [ u ];
				skin_quad made;
				bool grows = true;

				if ( !kind )
					continue;

				while ( u + made.wide < CHUNKS_SIDE && shown [ v ] [ u + made.wide ] == kind )
					made.wide++;

				while ( v + made.tall < CHUNKS_SIDE && grows ) {

					for ( int32_t i = 0; i < made.wide; i++ )
						grows = grows && shown [ v + made.tall ] [ u + i ] == kind;

					made.tall += grows ? 1 : 0;

				}

				for ( int32_t j = 0; j < made.tall; j++ )
					for ( int32_t i = 0; i < made.wide; i++ )
						shown [ v + j ] [ u + i ] = 0;

				made.low [ axis ] = cell [ axis ] + ( side > 0 ? 1 : 0 );
				made.low [ across ] = base [ across ] + u;
				made.low [ along ] = base [ along ] + v;
				made.axis = axis;
				made.side = side;
				made.kind = kind;
				out.push ( made );

			}

		}

	}

}

uint64_t sim::skinning_key ( const int32_t* at ) {

	static_assert ( CHUNKS_MOST * CHUNKS_SIDE < 1 << SKINNING_SHIFT, "a corner of a volume fits its key" );

	return ( ( static_cast < uint64_t > ( at [ 0 ] ) << SKINNING_SHIFT | static_cast < uint64_t > ( at [ 1 ] ) ) << SKINNING_SHIFT ) | static_cast < uint64_t > ( at [ 2 ] );

}

void sim::skinning_quad_corners ( const skin_quad& of, int32_t out [ 4 ] [ 3 ] ) {

	int32_t across = ( of.axis + 1 ) % 3;
	int32_t along = ( of.axis + 2 ) % 3;

	for ( int32_t c = 0; c < 4; c++ ) {

		int32_t turn = of.side > 0 ? c : 3 - c;

		for ( int32_t i = 0; i < 3; i++ )
			out [ c ] [ i ] = of.low [ i ];

		out [ c ] [ across ] += turn == 1 || turn == 2 ? of.wide : 0;
		out [ c ] [ along ] += turn >= 2 ? of.tall : 0;

	}

}

void sim::skinning_keys ( const stock::list < skin_quad >& of, stock::list < uint64_t >& out ) {

	int32_t kept = 0;

	out.clear ( );
	out.reserve ( of.count ( ) * 4 );

	for ( const skin_quad& quad : of ) {

		int32_t corners [ 4 ] [ 3 ];

		skinning_quad_corners ( quad, corners );

		for ( const int32_t ( &corner ) [ 3 ] : corners )
			out.push ( skinning_key ( corner ) );

	}

	stock::sort_stable ( out, [ ] ( uint64_t a, uint64_t b ) {

		return a < b;

	} );

	for ( int32_t i = 0; i < out.count ( ); i++ )
		if ( i == 0 || out [ i ] != out [ kept - 1 ] )
			out [ kept++ ] = out [ i ];

	out.resize ( kept );

}

bool sim::skinning_has ( const stock::list < uint64_t >& keys, uint64_t key ) {

	int32_t from = 0;
	int32_t to = keys.count ( );

	while ( from < to ) {

		int32_t middle = ( from + to ) / 2;

		if ( keys [ middle ] < key )
			from = middle + 1;
		else
			to = middle;

	}

	return from < keys.count ( ) && keys [ from ] == key;

}

void sim::skinning_join ( const stock::list < skin_quad >& of, float cell, skin_mesh& out ) {

	stock::list < uint64_t > keys;

	out.points.clear ( );
	out.corners.clear ( );
	out.kinds.clear ( );
	skinning_keys ( of, keys );

	for ( const skin_quad& quad : of ) {

		int32_t corners [ 4 ] [ 3 ];
		int32_t first = out.points.count ( );

		skinning_quad_corners ( quad, corners );

		for ( int32_t c = 0; c < 4; c++ ) {

			int32_t at [ 3 ] = { corners [ c ] [ 0 ], corners [ c ] [ 1 ], corners [ c ] [ 2 ] };
			const int32_t* to = corners [ ( c + 1 ) % 4 ];

			for ( bool start = true; at [ 0 ] != to [ 0 ] || at [ 1 ] != to [ 1 ] || at [ 2 ] != to [ 2 ]; start = false ) {

				if ( start || skinning_has ( keys, skinning_key ( at ) ) )
					out.points.push ( stock::vector3 { static_cast < float > ( at [ 0 ] ), static_cast < float > ( at [ 1 ] ), static_cast < float > ( at [ 2 ] ) } * cell );

				for ( int32_t i = 0; i < 3; i++ )
					at [ i ] += to [ i ] > at [ i ] ? 1 : to [ i ] < at [ i ] ? -1 : 0;

			}

		}

		int32_t round = out.points.count ( ) - first;

		if ( round == 4 ) {

			const int32_t two [ 6 ] = { first, first + 1, first + 2, first, first + 2, first + 3 };

			out.corners.add ( two, 6 );
			out.kinds.push ( static_cast < uint8_t > ( quad.kind ) );
			out.kinds.push ( static_cast < uint8_t > ( quad.kind ) );

			continue;

		}

		stock::vector3 a = { static_cast < float > ( corners [ 0 ] [ 0 ] ), static_cast < float > ( corners [ 0 ] [ 1 ] ), static_cast < float > ( corners [ 0 ] [ 2 ] ) };
		stock::vector3 b = { static_cast < float > ( corners [ 2 ] [ 0 ] ), static_cast < float > ( corners [ 2 ] [ 1 ] ), static_cast < float > ( corners [ 2 ] [ 2 ] ) };

		out.points.push ( ( a + b ) * 0.5f * cell );

		for ( int32_t i = 0; i < round; i++ ) {

			const int32_t one [ 3 ] = { first + round, first + i, first + ( i + 1 ) % round };

			out.corners.add ( one, 3 );
			out.kinds.push ( static_cast < uint8_t > ( quad.kind ) );

		}

	}

}

sim::chunk_place sim::skinning_groups ( const chunk_grid& of ) {

	return { ( of.head->across + SKINNING_GROUP - 1 ) / SKINNING_GROUP, ( of.head->up + SKINNING_GROUP - 1 ) / SKINNING_GROUP, ( of.head->deep + SKINNING_GROUP - 1 ) / SKINNING_GROUP };

}

void sim::skinning_marks ( const chunk_grid& of, stock::list < uint64_t >& out ) {

	out.clear ( );
	out.reserve ( chunks_count ( of ) );

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ ) {

		const chunk* held = chunks_stored ( of, slot );

		out.push ( held ? stock::hash_bytes ( held->kinds, CHUNKS_CELLS ) : static_cast < uint64_t > ( of.table [ slot ] ) );

	}

}

void sim::skinning_changed ( const stock::list < uint64_t >& was, const stock::list < uint64_t >& now, stock::list < int32_t >& out ) {

	out.clear ( );

	for ( int32_t slot = 0; slot < now.count ( ); slot++ )
		if ( was.count ( ) != now.count ( ) || was [ slot ] != now [ slot ] )
			out.push ( slot );

}

uint64_t sim::skinning_layer ( const chunk_grid& of, int32_t slot, int32_t axis, int32_t at ) {

	uint16_t solid [ CHUNKS_SIDE ] = { };

	for ( int32_t i = 0; i < CHUNKS_SIDE; i++ ) {

		if ( axis == 1 )
			solid [ i ] = static_cast < uint16_t > ( chunks_row ( of, slot, at * CHUNKS_SIDE + i ) );
		else if ( axis == 2 )
			solid [ i ] = static_cast < uint16_t > ( chunks_row ( of, slot, i * CHUNKS_SIDE + at ) );

		for ( int32_t k = 0; k < CHUNKS_SIDE && axis == 0; k++ )
			solid [ i ] = static_cast < uint16_t > ( solid [ i ] | ( chunks_row ( of, slot, i * CHUNKS_SIDE + k ) >> at & 1u ) << k );

	}

	return stock::hash_bytes ( solid, sizeof ( solid ) );

}

uint64_t sim::skinning_group_key ( const chunk_grid& of, const stock::list < uint64_t >& marks, chunk_place group ) {

	const int32_t low [ 3 ] = { group.x * SKINNING_GROUP, group.y * SKINNING_GROUP, group.z * SKINNING_GROUP };
	uint64_t key = 0;
	bool any = false;

	for ( int32_t y = -1; y <= SKINNING_GROUP; y++ ) {

		for ( int32_t z = -1; z <= SKINNING_GROUP; z++ ) {

			for ( int32_t x = -1; x <= SKINNING_GROUP; x++ ) {

				const int32_t at [ 3 ] = { low [ 0 ] + x, low [ 1 ] + y, low [ 2 ] + z };
				int32_t beside = ( x < 0 || x == SKINNING_GROUP ) + ( y < 0 || y == SKINNING_GROUP ) + ( z < 0 || z == SKINNING_GROUP );
				bool inside = at [ 0 ] >= 0 && at [ 1 ] >= 0 && at [ 2 ] >= 0 && at [ 0 ] < of.head->across && at [ 1 ] < of.head->up && at [ 2 ] < of.head->deep;
				int32_t slot = ( at [ 1 ] * of.head->deep + at [ 2 ] ) * of.head->across + at [ 0 ];
				int32_t axis = x < 0 || x == SKINNING_GROUP ? 0 : y < 0 || y == SKINNING_GROUP ? 1 : 2;
				bool before = x < 0 || y < 0 || z < 0;

				if ( beside > 1 )
					continue;

				uint64_t mark = !inside ? 0 : beside ? skinning_layer ( of, slot, axis, before ? CHUNKS_SIDE - 1 : 0 ) : marks [ slot ];

				any = any || ( beside == 0 && mark != 0 );
				key = stock::hash_bytes ( &mark, sizeof ( mark ), key );

			}

		}

	}

	return any ? key : 0;

}

void sim::skinning_group ( const chunk_grid& of, chunk_place group, float cell, skin_mesh& out ) {

	const int32_t base [ 3 ] = { group.x * SKINNING_GROUP * CHUNKS_SIDE, group.y * SKINNING_GROUP * CHUNKS_SIDE, group.z * SKINNING_GROUP * CHUNKS_SIDE };
	stock::list < skin_quad > quads;

	for ( int32_t i = 0; i < SKINNING_GROUP * SKINNING_GROUP * SKINNING_GROUP; i++ ) {

		int32_t x = group.x * SKINNING_GROUP + i % SKINNING_GROUP;
		int32_t z = group.z * SKINNING_GROUP + i / SKINNING_GROUP % SKINNING_GROUP;
		int32_t y = group.y * SKINNING_GROUP + i / SKINNING_GROUP / SKINNING_GROUP;

		if ( x < of.head->across && y < of.head->up && z < of.head->deep )
			skinning_chunk ( of, ( y * of.head->deep + z ) * of.head->across + x, quads );

	}

	for ( skin_quad& quad : quads )
		for ( int32_t axis = 0; axis < 3; axis++ )
			quad.low [ axis ] -= base [ axis ];

	skinning_join ( quads, cell, out );

}

void sim::skinning_build ( const chunk_grid& of, float cell, skin_mesh& out ) {

	stock::list < skin_quad > quads;

	for ( int32_t slot = 0; slot < chunks_count ( of ); slot++ )
		skinning_chunk ( of, slot, quads );

	skinning_join ( quads, cell, out );

}