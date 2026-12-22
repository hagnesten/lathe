#include "films/vp9/edges/edges.h"
#include "stock/essentials/basics/basics.h"

uint16_t films::vp9_mean ( int32_t a, int32_t b ) {

	return static_cast < uint16_t > ( ( a + b + 1 ) >> 1 );

}

uint16_t films::vp9_mean ( int32_t a, int32_t b, int32_t c ) {

	return static_cast < uint16_t > ( ( a + 2 * b + c + 2 ) >> 2 );

}

void films::vp9_edge_fill ( const vp9_edge& by, int32_t value ) {

	int32_t side = 1 << by.log;

	for ( int32_t i = 0; i < side; i++ )
		for ( int32_t j = 0; j < side; j++ )
			by.at [ i * by.stride + j ] = static_cast < uint16_t > ( value );

}

void films::vp9_edge_guess ( const vp9_edge& by, int32_t mode ) {

	uint16_t above_room [ VP9_EDGE_MOST * 2 + 1 ];
	uint16_t left [ VP9_EDGE_MOST ];
	uint16_t* above = above_room + 1;
	const int32_t middle = 1 << ( by.depth - 1 );
	const int32_t most = ( 1 << by.depth ) - 1;
	int32_t side = 1 << by.log;

	for ( int32_t i = 0; i < side; i++ ) {

		above [ i ] = by.above ? by.at [ stock::min ( i, by.across ) - by.stride ] : static_cast < uint16_t > ( middle - 1 );
		left [ i ] = by.left ? by.at [ stock::min ( i, by.down ) * by.stride - 1 ] : static_cast < uint16_t > ( middle + 1 );

	}

	for ( int32_t i = side; i < side * 2; i++ )
		above [ i ] = by.above && by.beyond && by.log == 2 ? by.at [ stock::min ( i, by.across ) - by.stride ] : above [ side - 1 ];

	above [ -1 ] = by.above && by.left ? by.at [ -1 - by.stride ] : static_cast < uint16_t > ( by.above ? middle + 1 : middle - 1 );

	if ( mode == 0 ) {

		int32_t sum = 0;

		for ( int32_t i = 0; i < side; i++ )
			sum += ( by.above ? above [ i ] : 0 ) + ( by.left ? left [ i ] : 0 );

		if ( by.above && by.left )
			sum = ( sum + side ) >> ( by.log + 1 );
		else
			sum = by.above || by.left ? ( sum + ( side >> 1 ) ) >> by.log : middle;

		vp9_edge_fill ( by, sum );

	} else if ( mode == 1 ) {

		for ( int32_t i = 0; i < side; i++ )
			for ( int32_t j = 0; j < side; j++ )
				by.at [ i * by.stride + j ] = above [ j ];

	} else if ( mode == 2 ) {

		for ( int32_t i = 0; i < side; i++ )
			for ( int32_t j = 0; j < side; j++ )
				by.at [ i * by.stride + j ] = left [ i ];

	} else if ( mode == 9 ) {

		for ( int32_t i = 0; i < side; i++ ) {

			int32_t add = left [ i ] - above [ -1 ];

			for ( int32_t j = 0; j < side; j++ )
				by.at [ i * by.stride + j ] = static_cast < uint16_t > ( stock::clamp ( above [ j ] + add, 0, most ) );

		}

	} else
		vp9_edge_slant ( by, mode, above, left );

}

void films::vp9_edge_slant ( const vp9_edge& by, int32_t mode, const uint16_t* above, const uint16_t* left ) {

	uint16_t line_room [ VP9_EDGE_MOST * 2 + 2 ];
	uint16_t* corner = line_room + VP9_EDGE_MOST;
	int32_t side = 1 << by.log;

	for ( int32_t i = 0; i < side; i++ )
		corner [ -1 - i ] = left [ i ];

	for ( int32_t i = -1; i < side; i++ )
		corner [ i + 1 ] = above [ i ];

	for ( int32_t i = 0; i < side; i++ ) {

		uint16_t* out = by.at + i * by.stride;

		for ( int32_t j = 0; j < side; j++ ) {

			if ( mode == 3 )
				out [ j ] = i + j + 2 < side * 2 ? vp9_mean ( above [ i + j ], above [ i + j + 1 ], above [ i + j + 2 ] ) : above [ side * 2 - 1 ];
			else if ( mode == 8 )
				out [ j ] = i & 1 ? vp9_mean ( above [ i / 2 + j ], above [ i / 2 + j + 1 ], above [ i / 2 + j + 2 ] ) : vp9_mean ( above [ i / 2 + j ], above [ i / 2 + j + 1 ] );
			else if ( mode == 4 )
				out [ j ] = vp9_mean ( corner [ j - i - 1 ], corner [ j - i ], corner [ j - i + 1 ] );
			else if ( mode == 5 ) {

				int32_t from = 2 * j - i;
				int32_t at = j - ( i >> 1 );

				if ( from >= 0 )
					out [ j ] = i & 1 ? vp9_mean ( corner [ at - 1 ], corner [ at ], corner [ at + 1 ] ) : vp9_mean ( corner [ at ], corner [ at + 1 ] );
				else
					out [ j ] = vp9_mean ( corner [ from ], corner [ from + 1 ], corner [ from + 2 ] );

			} else if ( mode == 6 ) {

				int32_t from = 2 * i - j;
				int32_t at = i - ( j >> 1 );

				if ( from >= 0 )
					out [ j ] = j & 1 ? vp9_mean ( corner [ 1 - at ], corner [ -at ], corner [ -at - 1 ] ) : vp9_mean ( corner [ -at ], corner [ -at - 1 ] );
				else
					out [ j ] = vp9_mean ( corner [ -from ], corner [ -from - 1 ], corner [ -from - 2 ] );

			} else {

				int32_t at = i + ( j >> 1 );
				int32_t a = left [ stock::min ( at, side - 1 ) ];
				int32_t b = left [ stock::min ( at + 1, side - 1 ) ];
				int32_t c = left [ stock::min ( at + 2, side - 1 ) ];

				out [ j ] = j & 1 ? vp9_mean ( a, b, c ) : vp9_mean ( a, b );

			}

		}

	}

}