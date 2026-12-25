#include "sim/voxels/seeking/seeking.h"
#include "stock/math/scalar/scalar.h"

sim::seek_walk sim::seeking_start ( const float* from, const float* along, float distance, int32_t axis, float side, const int32_t* low, const int32_t* high ) {

	seek_walk made;

	made.distance = distance;
	made.axis = axis;

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t cell = static_cast < int32_t > ( stock::floor ( ( from [ i ] + along [ i ] * distance ) / side ) );

		made.step [ i ] = along [ i ] > 0.0f ? 1 : along [ i ] < 0.0f ? -1 : 0;

		if ( i == axis )
			cell = made.step [ i ] > 0 ? low [ i ] : high [ i ];

		made.at [ i ] = stock::clamp ( cell, low [ i ], high [ i ] );
		made.each [ i ] = made.step [ i ] ? side / stock::abs ( along [ i ] ) : SEEKING_NEVER;
		made.next [ i ] = made.step [ i ] ? ( static_cast < float > ( made.at [ i ] + ( made.step [ i ] > 0 ? 1 : 0 ) ) * side - from [ i ] ) / along [ i ] : SEEKING_NEVER;

	}

	return made;

}

void sim::seeking_step ( seek_walk& walk ) {

	int32_t axis = walk.next [ 0 ] <= walk.next [ 1 ] ? 0 : 1;

	axis = walk.next [ axis ] <= walk.next [ 2 ] ? axis : 2;
	walk.distance = stock::max ( walk.distance, walk.next [ axis ] );
	walk.next [ axis ] += walk.each [ axis ];
	walk.at [ axis ] += walk.step [ axis ];
	walk.axis = axis;

}

bool sim::seeking_enter ( const float* from, const float* along, const float* size, float most, float& distance, int32_t& axis ) {

	float past = most;

	distance = 0.0f;
	axis = -1;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( along [ i ] == 0.0f ) {

			if ( from [ i ] < 0.0f || from [ i ] >= size [ i ] )
				return false;

			continue;

		}

		float a = ( 0.0f - from [ i ] ) / along [ i ];
		float b = ( size [ i ] - from [ i ] ) / along [ i ];

		if ( stock::min ( a, b ) > distance ) {

			distance = stock::min ( a, b );
			axis = i;

		}

		past = stock::min ( past, stock::max ( a, b ) );

	}

	return distance <= past;

}

bool sim::seeking_chunk ( const chunk_grid& of, const float* from, const float* along, float most, const seek_walk& outer, seek_hit& out ) {

	int32_t low [ 3 ] = { };
	int32_t high [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		low [ i ] = outer.at [ i ] * CHUNKS_SIDE;
		high [ i ] = low [ i ] + CHUNKS_SIDE - 1;

	}

	seek_walk walk = seeking_start ( from, along, outer.distance, outer.axis, 1.0f, low, high );

	while ( walk.distance <= most ) {

		uint32_t kind = chunks_kind ( of, walk.at [ 0 ], walk.at [ 1 ], walk.at [ 2 ] );

		if ( kind ) {

			out.cell = { walk.at [ 0 ], walk.at [ 1 ], walk.at [ 2 ] };
			out.distance = walk.distance;
			out.kind = kind;
			out.axis = walk.axis;
			out.side = walk.axis < 0 ? 0 : -walk.step [ walk.axis ];

			return true;

		}

		seeking_step ( walk );

		if ( walk.at [ walk.axis ] < low [ walk.axis ] || walk.at [ walk.axis ] > high [ walk.axis ] )
			return false;

	}

	return false;

}

bool sim::seeking_ray ( const chunk_grid& of, stock::vector3 from, stock::vector3 along, float most, seek_hit& out ) {

	const float start [ 3 ] = { from.x, from.y, from.z };
	const float way [ 3 ] = { along.x, along.y, along.z };
	const int32_t low [ 3 ] = { };
	const int32_t high [ 3 ] = { of.head->across - 1, of.head->up - 1, of.head->deep - 1 };
	const float side = static_cast < float > ( CHUNKS_SIDE );
	const float size [ 3 ] = { static_cast < float > ( of.head->across ) * side, static_cast < float > ( of.head->up ) * side, static_cast < float > ( of.head->deep ) * side };
	float distance = 0.0f;
	int32_t axis = -1;

	out = seek_hit ( );

	if ( ( way [ 0 ] == 0.0f && way [ 1 ] == 0.0f && way [ 2 ] == 0.0f ) || !seeking_enter ( start, way, size, most, distance, axis ) )
		return false;

	seek_walk walk = seeking_start ( start, way, distance, axis, side, low, high );

	while ( walk.distance <= most ) {

		int32_t slot = chunks_slot ( of, walk.at [ 0 ], walk.at [ 1 ], walk.at [ 2 ] );

		if ( chunks_solid ( of, slot ) && seeking_chunk ( of, start, way, most, walk, out ) )
			return true;

		seeking_step ( walk );

		if ( walk.at [ walk.axis ] < 0 || walk.at [ walk.axis ] > high [ walk.axis ] )
			return false;

	}

	return false;

}