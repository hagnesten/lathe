#include "sim/voxels/carving/carving.h"
#include "stock/math/scalar/scalar.h"

int32_t sim::carving_fine ( float cells ) {

	float most = static_cast < float > ( CARVING_REACH );

	return static_cast < int32_t > ( stock::floor ( stock::clamp ( cells * static_cast < float > ( CARVING_FINE ), -most, most ) + 0.5f ) );

}

sim::carve_shape sim::carving_ball ( stock::vector3 at, float radius, uint32_t power ) {

	carve_shape made;

	made.form = carve_form::BALL;
	made.at [ 0 ] = carving_fine ( at.x );
	made.at [ 1 ] = carving_fine ( at.y );
	made.at [ 2 ] = carving_fine ( at.z );
	made.radius = carving_fine ( stock::max ( radius, 0.0f ) );
	made.power = power;

	return made;

}

sim::carve_shape sim::carving_capsule ( stock::vector3 at, stock::vector3 to, float radius, uint32_t power ) {

	carve_shape made = carving_ball ( at, radius, power );

	made.form = carve_form::CAPSULE;
	made.to [ 0 ] = carving_fine ( to.x );
	made.to [ 1 ] = carving_fine ( to.y );
	made.to [ 2 ] = carving_fine ( to.z );

	return made;

}

sim::carve_shape sim::carving_box ( stock::vector3 at, const stock::vector3* axes, stock::vector3 half, uint32_t power ) {

	carve_shape made = carving_ball ( at, 0.0f, power );
	float one = static_cast < float > ( 1 << CARVING_AXIS_SHIFT );

	made.form = carve_form::BOX;
	made.half [ 0 ] = carving_fine ( stock::max ( half.x, 0.0f ) );
	made.half [ 1 ] = carving_fine ( stock::max ( half.y, 0.0f ) );
	made.half [ 2 ] = carving_fine ( stock::max ( half.z, 0.0f ) );

	for ( int32_t i = 0; i < 3; i++ ) {

		made.axes [ i ] [ 0 ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( axes [ i ].x, -1.0f, 1.0f ) * one + 0.5f ) );
		made.axes [ i ] [ 1 ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( axes [ i ].y, -1.0f, 1.0f ) * one + 0.5f ) );
		made.axes [ i ] [ 2 ] = static_cast < int32_t > ( stock::floor ( stock::clamp ( axes [ i ].z, -1.0f, 1.0f ) * one + 0.5f ) );

	}

	return made;

}

void sim::carving_reach ( const carve_shape& of, chunk_place& low, chunk_place& high ) {

	int32_t least [ 3 ] = { };
	int32_t most [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		int64_t reach = of.radius;
		int32_t other = of.form == carve_form::CAPSULE ? of.to [ i ] : of.at [ i ];

		if ( of.form == carve_form::BOX ) {

			reach = 1;

			for ( int32_t a = 0; a < 3; a++ )
				reach += ( static_cast < int64_t > ( stock::abs ( of.axes [ a ] [ i ] ) ) * of.half [ a ] >> CARVING_AXIS_SHIFT ) + 1;

		}

		least [ i ] = static_cast < int32_t > ( ( static_cast < int64_t > ( stock::min ( of.at [ i ], other ) ) - reach ) >> 8 );
		most [ i ] = static_cast < int32_t > ( ( static_cast < int64_t > ( stock::max ( of.at [ i ], other ) ) + reach ) >> 8 );

	}

	static_assert ( CARVING_FINE == 1 << 8, "a cell is 256 parts wide" );
	low = { least [ 0 ], least [ 1 ], least [ 2 ] };
	high = { most [ 0 ], most [ 1 ], most [ 2 ] };

}

uint32_t sim::carving_share ( const carve_shape& of, int32_t x, int32_t y, int32_t z ) {

	const int32_t cell [ 3 ] = { x, y, z };
	const uint32_t whole = 1u << CARVING_SHARE_SHIFT;
	int64_t away [ 3 ] = { };
	int64_t far = 0;

	for ( int32_t i = 0; i < 3; i++ )
		away [ i ] = static_cast < int64_t > ( cell [ i ] ) * CARVING_FINE + CARVING_FINE / 2 - of.at [ i ];

	if ( of.form == carve_form::BOX ) {

		for ( int32_t a = 0; a < 3; a++ ) {

			int64_t along = away [ 0 ] * of.axes [ a ] [ 0 ] + away [ 1 ] * of.axes [ a ] [ 1 ] + away [ 2 ] * of.axes [ a ] [ 2 ];

			if ( stock::abs ( along ) > static_cast < int64_t > ( of.half [ a ] ) << CARVING_AXIS_SHIFT )
				return 0;

		}

		return whole;

	}

	if ( of.form == carve_form::CAPSULE ) {

		int64_t line [ 3 ] = { };
		int64_t length = 0;
		int64_t along = 0;

		for ( int32_t i = 0; i < 3; i++ ) {

			line [ i ] = static_cast < int64_t > ( of.to [ i ] ) - of.at [ i ];
			length += line [ i ] * line [ i ];
			along += line [ i ] * away [ i ];

		}

		along = stock::clamp ( along, static_cast < int64_t > ( 0 ), length );

		for ( int32_t i = 0; i < 3 && length > 0; i++ )
			away [ i ] -= line [ i ] * ( ( along << 12 ) / length ) / 4096;

	}

	for ( int64_t one : away )
		far += one * one;

	int64_t round = static_cast < int64_t > ( of.radius ) * of.radius;

	if ( far > round || round == 0 )
		return 0;

	return stock::max ( static_cast < uint32_t > ( ( ( round - far ) << CARVING_SHARE_SHIFT ) / round ), 1u );

}

bool sim::carving_grow ( stock::list < uint8_t >& bytes, const carve_shape& with ) {

	chunk_grid grid;
	chunk_place low;
	chunk_place high;

	if ( !chunks_open ( bytes.data ( ), bytes.count ( ), grid ) )
		return false;

	carving_reach ( with, low, high );

	return chunks_grow ( bytes, chunks_need ( grid, low, high ) );

}

bool sim::carving_cut ( chunk_grid& of, const carve_shape& with, const uint32_t* strengths, carve_tally& out ) {

	return carving_each ( of, with, [ & ] ( uint32_t was, int32_t x, int32_t y, int32_t z ) {

		if ( !was )
			return was;

		uint64_t share = carving_share ( with, x, y, z );

		if ( !share || ( with.power != CARVING_ALL && share * with.power >> CARVING_SHARE_SHIFT < strengths [ was ] ) )
			return was;

		return 0u;

	}, out );

}

bool sim::carving_fill ( chunk_grid& of, const carve_shape& with, uint32_t kind, carve_tally& out ) {

	if ( kind >= CHUNKS_STORED )
		return false;

	return carving_each ( of, with, [ & ] ( uint32_t was, int32_t x, int32_t y, int32_t z ) {

		return carving_share ( with, x, y, z ) ? kind : was;

	}, out );

}