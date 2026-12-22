#include "video/waves/waves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void video::waves_forward ( const uint8_t* wanted, int32_t wanted_stride, const uint8_t* guessed, int32_t guessed_stride, int16_t* out ) {

	int32_t held [ 16 ];

	for ( int32_t r = 0; r < 4; r++ ) {

		int32_t left [ 4 ];

		for ( int32_t i = 0; i < 4; i++ )
			left [ i ] = ( wanted [ r * wanted_stride + i ] - guessed [ r * guessed_stride + i ] ) * 8;

		int32_t outer = left [ 0 ] - left [ 3 ];
		int32_t inner = left [ 1 ] - left [ 2 ];

		held [ r * 4 ] = left [ 0 ] + left [ 1 ] + left [ 2 ] + left [ 3 ];
		held [ r * 4 + 1 ] = ( outer * 5352 + inner * 2217 + 2048 ) >> 12;
		held [ r * 4 + 2 ] = left [ 0 ] - left [ 1 ] - left [ 2 ] + left [ 3 ];
		held [ r * 4 + 3 ] = ( outer * 2217 - inner * 5352 + 2048 ) >> 12;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t outer = held [ i ] - held [ i + 12 ];
		int32_t inner = held [ i + 4 ] - held [ i + 8 ];

		out [ i ] = static_cast < int16_t > ( ( held [ i ] + held [ i + 4 ] + held [ i + 8 ] + held [ i + 12 ] + 8 ) >> 4 );
		out [ i + 4 ] = static_cast < int16_t > ( ( outer * 5352 + inner * 2217 + 32768 ) >> 16 );
		out [ i + 8 ] = static_cast < int16_t > ( ( held [ i ] - held [ i + 4 ] - held [ i + 8 ] + held [ i + 12 ] + 8 ) >> 4 );
		out [ i + 12 ] = static_cast < int16_t > ( ( outer * 2217 - inner * 5352 + 32768 ) >> 16 );

	}

}

void video::waves_gather ( const int16_t* blocks, int16_t* means ) {

	int32_t held [ 16 ];

	for ( int32_t r = 0; r < 4; r++ ) {

		int32_t sides = blocks [ r * 64 ] + blocks [ r * 64 + 48 ];
		int32_t middle = blocks [ r * 64 + 16 ] + blocks [ r * 64 + 32 ];
		int32_t outer = blocks [ r * 64 ] - blocks [ r * 64 + 48 ];
		int32_t inner = blocks [ r * 64 + 16 ] - blocks [ r * 64 + 32 ];

		held [ r * 4 ] = sides + middle;
		held [ r * 4 + 1 ] = outer + inner;
		held [ r * 4 + 2 ] = sides - middle;
		held [ r * 4 + 3 ] = outer - inner;

	}

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t sides = held [ i ] + held [ i + 12 ];
		int32_t middle = held [ i + 4 ] + held [ i + 8 ];
		int32_t outer = held [ i ] - held [ i + 12 ];
		int32_t inner = held [ i + 4 ] - held [ i + 8 ];

		means [ i ] = static_cast < int16_t > ( ( sides + middle ) / 2 );
		means [ i + 4 ] = static_cast < int16_t > ( ( outer + inner ) / 2 );
		means [ i + 8 ] = static_cast < int16_t > ( ( sides - middle ) / 2 );
		means [ i + 12 ] = static_cast < int16_t > ( ( outer - inner ) / 2 );

	}

}

bool video::waves_levels ( const int16_t* values, int32_t first, const int32_t* steps, float round, int16_t* out ) {

	const float shares [ 2 ] = { 1.0f / static_cast < float > ( steps [ 0 ] ), 1.0f / static_cast < float > ( steps [ 1 ] ) };
	bool any = false;

	for ( int32_t i = first; i < 16; i++ ) {

		int32_t whole = static_cast < int32_t > ( static_cast < float > ( stock::abs ( static_cast < int32_t > ( values [ i ] ) ) ) * shares [ i > 0 ? 1 : 0 ] + round );
		int32_t size = stock::min ( whole, WAVES_LEVEL_MOST );

		out [ i ] = static_cast < int16_t > ( values [ i ] < 0 ? -size : size );
		any = any || size > 0;

	}

	return any;

}

void video::waves_values ( const int16_t* levels, const int32_t* steps, int16_t* out ) {

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = static_cast < int16_t > ( levels [ i ] * steps [ i > 0 ? 1 : 0 ] );

}