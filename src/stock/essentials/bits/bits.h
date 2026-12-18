#pragma once

#include "stock/essentials/integers/integers.h"

namespace stock {

	typedef unsigned __int128 uint128_t;

	constexpr int32_t leading_zeros ( uint64_t value ) {

		return value ? __builtin_clzll ( value ) : 64;

	}

	constexpr int32_t trailing_zeros ( uint64_t value ) {

		return value ? __builtin_ctzll ( value ) : 64;

	}

	constexpr int32_t bit_width ( uint64_t value ) {

		return 64 - leading_zeros ( value );

	}

	constexpr int32_t bit_count ( uint64_t value ) {

		return __builtin_popcountll ( value );

	}

	constexpr uint64_t rotate_left ( uint64_t value, int32_t by ) {

		return ( value << ( by & 63 ) ) | ( value >> ( ( 64 - by ) & 63 ) );

	}

	constexpr uint64_t rotate_right ( uint64_t value, int32_t by ) {

		return ( value >> ( by & 63 ) ) | ( value << ( ( 64 - by ) & 63 ) );

	}

	constexpr uint32_t reverse_bits_32 ( uint32_t value ) {

		return __builtin_bitreverse32 ( value );

	}

	constexpr uint32_t rotate_left_32 ( uint32_t value, int32_t by ) {

		return ( value << ( by & 31 ) ) | ( value >> ( ( 32 - by ) & 31 ) );

	}

	constexpr uint64_t multiply_wide ( uint64_t a, uint64_t b, uint64_t& high ) {

		uint128_t product = static_cast < uint128_t > ( a ) * b;

		high = static_cast < uint64_t > ( product >> 64 );

		return static_cast < uint64_t > ( product );

	}

	constexpr uint64_t multiply_high ( uint64_t a, uint64_t b ) {

		return static_cast < uint64_t > ( ( static_cast < uint128_t > ( a ) * b ) >> 64 );

	}

}