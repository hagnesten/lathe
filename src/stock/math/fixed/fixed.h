#pragma once

#include "stock/essentials/integers/integers.h"

#define FIXED_SHIFT 32
#define FIXED_ONE 0x100000000ll
#define FIXED_MOST 0x7FFFFFFFFFFFFFFFll
#define FIXED_LEAST ( -0x7FFFFFFFFFFFFFFFll - 1 )

namespace stock {

	struct fixed {

		int64_t raw = 0;

	};

	constexpr fixed fixed_raw ( int64_t raw ) {

		return { raw };

	}

	constexpr bool operator == ( fixed a, fixed b ) {

		return a.raw == b.raw;

	}

	constexpr bool operator != ( fixed a, fixed b ) {

		return a.raw != b.raw;

	}

	constexpr bool operator < ( fixed a, fixed b ) {

		return a.raw < b.raw;

	}

	constexpr bool operator <= ( fixed a, fixed b ) {

		return a.raw <= b.raw;

	}

	constexpr bool operator > ( fixed a, fixed b ) {

		return a.raw > b.raw;

	}

	constexpr bool operator >= ( fixed a, fixed b ) {

		return a.raw >= b.raw;

	}

	fixed fixed_of ( int32_t whole );

	fixed fixed_of ( double value );

	double fixed_real ( fixed a );

	int32_t fixed_whole ( fixed a );

	fixed operator + ( fixed a, fixed b );

	fixed operator - ( fixed a, fixed b );

	fixed operator - ( fixed a );

	fixed operator * ( fixed a, fixed b );

	fixed operator / ( fixed a, fixed b );

	fixed fixed_saturate ( __int128 value );

	fixed fixed_floor ( fixed a );

	fixed fixed_ceil ( fixed a );

	fixed fixed_round ( fixed a );

	fixed fixed_abs ( fixed a );

	fixed fixed_sqrt ( fixed a );

	fixed fixed_lerp ( fixed from, fixed to, fixed amount );

}