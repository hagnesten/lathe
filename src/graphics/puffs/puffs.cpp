#include "graphics/puffs/puffs.h"
#include "stock/math/scalar/scalar.h"

uint32_t graphics::puffs_mixed ( int32_t x, int32_t y, int32_t z, uint32_t seed ) {

	uint32_t mixed = static_cast < uint32_t > ( x ) * 1597334677u ^ static_cast < uint32_t > ( y ) * 3812015801u ^ static_cast < uint32_t > ( z ) * 2798796415u ^ seed * 2654435769u;

	mixed = ( mixed ^ ( mixed >> 15 ) ) * 2246822519u;
	mixed = ( mixed ^ ( mixed >> 13 ) ) * 3266489917u;

	return mixed ^ ( mixed >> 16 );

}

float graphics::puffs_slope ( uint32_t mixed, float x, float y, float z ) {

	uint32_t way = mixed % 12;
	float one = way < 8 ? x : y;
	float other = way < 4 ? y : z;

	return ( mixed & 256u ? -one : one ) + ( mixed & 512u ? -other : other );

}

float graphics::puffs_rolling ( const stock::vector3& at, int32_t cells, uint32_t seed ) {

	stock::vector3 scaled = at * static_cast < float > ( cells );
	int32_t cell [ 3 ] = { static_cast < int32_t > ( scaled.x ), static_cast < int32_t > ( scaled.y ), static_cast < int32_t > ( scaled.z ) };
	float part [ 3 ] = { scaled.x - static_cast < float > ( cell [ 0 ] ), scaled.y - static_cast < float > ( cell [ 1 ] ), scaled.z - static_cast < float > ( cell [ 2 ] ) };
	float sum = 0.0f;

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		int32_t step [ 3 ] = { corner & 1, ( corner >> 1 ) & 1, corner >> 2 };
		float off [ 3 ];
		float share = 1.0f;

		for ( int32_t i = 0; i < 3; i++ ) {

			off [ i ] = part [ i ] - static_cast < float > ( step [ i ] );

			float near = 1.0f - stock::abs ( off [ i ] );

			share *= near * near * near * ( near * ( near * 6.0f - 15.0f ) + 10.0f );

		}

		sum += share * puffs_slope ( puffs_mixed ( ( cell [ 0 ] + step [ 0 ] ) % cells, ( cell [ 1 ] + step [ 1 ] ) % cells, ( cell [ 2 ] + step [ 2 ] ) % cells, seed ), off [ 0 ], off [ 1 ], off [ 2 ] );

	}

	return sum;

}

void graphics::puffs_middles ( int32_t cells, uint32_t seed, stock::list < stock::vector3 >& out ) {

	out.clear ( );

	for ( int32_t z = 0; z < cells; z++ ) {

		for ( int32_t y = 0; y < cells; y++ ) {

			for ( int32_t x = 0; x < cells; x++ ) {

				uint32_t mixed = puffs_mixed ( x, y, z, seed );

				out.push ( { static_cast < float > ( mixed & 1023u ) / 1024.0f, static_cast < float > ( ( mixed >> 10 ) & 1023u ) / 1024.0f, static_cast < float > ( ( mixed >> 20 ) & 1023u ) / 1024.0f } );

			}

		}

	}

}

float graphics::puffs_lumps ( const stock::vector3& at, int32_t cells, const stock::list < stock::vector3 >& middles ) {

	stock::vector3 scaled = at * static_cast < float > ( cells );
	int32_t cell [ 3 ] = { static_cast < int32_t > ( scaled.x ), static_cast < int32_t > ( scaled.y ), static_cast < int32_t > ( scaled.z ) };
	stock::vector3 part = { scaled.x - static_cast < float > ( cell [ 0 ] ), scaled.y - static_cast < float > ( cell [ 1 ] ), scaled.z - static_cast < float > ( cell [ 2 ] ) };
	float nearest = 1.0f;

	for ( int32_t z = -1; z <= 1; z++ ) {

		for ( int32_t y = -1; y <= 1; y++ ) {

			for ( int32_t x = -1; x <= 1; x++ ) {

				int32_t index = ( ( cell [ 2 ] + z + cells ) % cells * cells + ( cell [ 1 ] + y + cells ) % cells ) * cells + ( cell [ 0 ] + x + cells ) % cells;
				stock::vector3 off = middles [ index ] + stock::vector3 { static_cast < float > ( x ), static_cast < float > ( y ), static_cast < float > ( z ) } - part;

				nearest = stock::min ( nearest, stock::dot ( off, off ) );

			}

		}

	}

	return 1.0f - stock::sqrt ( nearest );

}

void graphics::puffs_even ( const stock::list < float >& from, int32_t height, int32_t channel, stock::list < uint8_t >& out ) {

	const int32_t across = PUFFS_SIZE * PUFFS_SIZE;
	int32_t levels [ PUFFS_LEVELS ] = { };
	int32_t first = height * PUFFS_SIZE;
	float least = from [ first ];
	float most = from [ first ];

	for ( int32_t i = 0; i < across; i++ ) {

		float one = from [ first + i / PUFFS_SIZE * across + i % PUFFS_SIZE ];

		least = stock::min ( least, one );
		most = stock::max ( most, one );

	}

	float scale = static_cast < float > ( PUFFS_LEVELS - 1 ) / ( most - least );

	for ( int32_t i = 0; i < across; i++ )
		levels [ static_cast < int32_t > ( ( from [ first + i / PUFFS_SIZE * across + i % PUFFS_SIZE ] - least ) * scale ) ]++;

	for ( int32_t i = 1; i < PUFFS_LEVELS; i++ )
		levels [ i ] += levels [ i - 1 ];

	for ( int32_t i = 0; i < across; i++ ) {

		int32_t at = first + i / PUFFS_SIZE * across + i % PUFFS_SIZE;

		out [ at * 4 + channel ] = static_cast < uint8_t > ( levels [ static_cast < int32_t > ( ( from [ at ] - least ) * scale ) ] * 255 / across );

	}

}

void graphics::puffs_fill ( stock::list < uint8_t >& out ) {

	stock::list < stock::vector3 > middles [ 4 ];
	stock::list < float > shape;
	stock::list < float > rough;
	stock::list < float > cover;

	for ( int32_t i = 0; i < 4; i++ )
		puffs_middles ( 4 << i, static_cast < uint32_t > ( i + 1 ), middles [ i ] );

	for ( int32_t z = 0; z < PUFFS_SIZE; z++ ) {

		for ( int32_t y = 0; y < PUFFS_SIZE; y++ ) {

			for ( int32_t x = 0; x < PUFFS_SIZE; x++ ) {

				stock::vector3 at = stock::vector3 { static_cast < float > ( x ) + 0.5f, static_cast < float > ( y ) + 0.5f, static_cast < float > ( z ) + 0.5f } / static_cast < float > ( PUFFS_SIZE );
				float lumps [ 4 ];

				for ( int32_t i = 0; i < 4; i++ )
					lumps [ i ] = puffs_lumps ( at, 4 << i, middles [ i ] );

				float rolled = puffs_rolling ( at, 4, 11 ) + puffs_rolling ( at, 8, 12 ) * 0.5f + puffs_rolling ( at, 16, 13 ) * 0.25f;

				shape.push ( rolled + ( lumps [ 0 ] * 0.625f + lumps [ 1 ] * 0.25f + lumps [ 2 ] * 0.125f ) * 1.5f );
				rough.push ( lumps [ 1 ] * 0.625f + lumps [ 2 ] * 0.25f + lumps [ 3 ] * 0.125f );
				cover.push ( puffs_rolling ( at, 3, 21 ) + puffs_rolling ( at, 7, 22 ) * 0.5f );

			}

		}

	}

	out.clear ( );
	out.fill ( PUFFS_SIZE * PUFFS_SIZE * PUFFS_SIZE * 4, 255 );

	for ( int32_t height = 0; height < PUFFS_SIZE; height++ ) {

		puffs_even ( shape, height, 0, out );
		puffs_even ( rough, height, 1, out );
		puffs_even ( cover, height, 2, out );

	}

}