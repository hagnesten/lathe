#pragma once

#include "stock/essentials/integers/integers.h"

namespace image {

	struct astc_ends {

		int32_t colors [ 2 ] [ 4 ] = { };
		bool wide_color = false;
		bool wide_alpha = false;

	};

	void astc_shift_sign ( int32_t& moved, int32_t& base );

	void astc_pair ( astc_ends& out, const int32_t a [ 4 ], const int32_t b [ 4 ], bool contract );

	void astc_ends_scaled ( const uint8_t* in, astc_ends& out );

	void astc_ends_wide ( const uint8_t* in, astc_ends& out );

	void astc_ends_wide_alpha ( const uint8_t* in, astc_ends& out );

	void astc_ends_read ( int32_t mode, const uint8_t* in, astc_ends& out );

}