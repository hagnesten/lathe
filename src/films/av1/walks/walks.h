#pragma once

#include "stock/essentials/integers/integers.h"

namespace films {

	template < int32_t wide, int32_t high >
	struct av1_walk {

		uint16_t places [ wide * high ] = { };

	};

	template < int32_t wide, int32_t high >
	constexpr av1_walk < wide, high > av1_walk_make ( ) {

		av1_walk < wide, high > out;
		int32_t at = 0;

		for ( int32_t slant = 0; slant < wide + high - 1; slant++ )
			for ( int32_t i = 0; i <= slant; i++ ) {

				bool rising = wide == high ? ( slant & 1 ) != 0 : high > wide;
				int32_t row = rising ? i : slant - i;
				int32_t col = slant - row;

				if ( row < high && col < wide )
					out.places [ at++ ] = static_cast < uint16_t > ( row * wide + col );

			}

		return out;

	}

	inline constexpr av1_walk < 4, 4 > av1_walk_4x4 = av1_walk_make < 4, 4 > ( );

	inline constexpr av1_walk < 8, 8 > av1_walk_8x8 = av1_walk_make < 8, 8 > ( );

	inline constexpr av1_walk < 16, 16 > av1_walk_16x16 = av1_walk_make < 16, 16 > ( );

	inline constexpr av1_walk < 32, 32 > av1_walk_32x32 = av1_walk_make < 32, 32 > ( );

	inline constexpr av1_walk < 4, 8 > av1_walk_4x8 = av1_walk_make < 4, 8 > ( );

	inline constexpr av1_walk < 8, 4 > av1_walk_8x4 = av1_walk_make < 8, 4 > ( );

	inline constexpr av1_walk < 8, 16 > av1_walk_8x16 = av1_walk_make < 8, 16 > ( );

	inline constexpr av1_walk < 16, 8 > av1_walk_16x8 = av1_walk_make < 16, 8 > ( );

	inline constexpr av1_walk < 16, 32 > av1_walk_16x32 = av1_walk_make < 16, 32 > ( );

	inline constexpr av1_walk < 32, 16 > av1_walk_32x16 = av1_walk_make < 32, 16 > ( );

	inline constexpr av1_walk < 4, 16 > av1_walk_4x16 = av1_walk_make < 4, 16 > ( );

	inline constexpr av1_walk < 16, 4 > av1_walk_16x4 = av1_walk_make < 16, 4 > ( );

	inline constexpr av1_walk < 8, 32 > av1_walk_8x32 = av1_walk_make < 8, 32 > ( );

	inline constexpr av1_walk < 32, 8 > av1_walk_32x8 = av1_walk_make < 32, 8 > ( );

	inline constexpr const uint16_t* av1_walks [ 19 ] = {

		av1_walk_4x4.places, av1_walk_8x8.places, av1_walk_16x16.places, av1_walk_32x32.places, av1_walk_32x32.places,
		av1_walk_4x8.places, av1_walk_8x4.places, av1_walk_8x16.places, av1_walk_16x8.places, av1_walk_16x32.places,
		av1_walk_32x16.places, av1_walk_32x32.places, av1_walk_32x32.places, av1_walk_4x16.places, av1_walk_16x4.places,
		av1_walk_8x32.places, av1_walk_32x8.places, av1_walk_16x32.places, av1_walk_32x16.places

	};

}