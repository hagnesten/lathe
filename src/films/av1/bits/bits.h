#pragma once

#include "stock/essentials/integers/integers.h"

#define AV1_BITS_LEAST 16
#define AV1_BITS_LOST 14

namespace films {

	struct av1_bits {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint64_t value = 0;
		int64_t beyond = 0;
		int32_t held = 0;
		uint32_t range = 32768;
		bool still = false;

	};

	void av1_bits_open ( av1_bits& from, const uint8_t* bytes, int64_t size, bool still );

	void av1_bits_fill ( av1_bits& from );

	bool av1_bits_over ( const av1_bits& from );

	inline void av1_bits_drop ( av1_bits& from, uint32_t before, uint32_t after ) {

		uint32_t range = before - after;
		int32_t shift = __builtin_clz ( range ) - 16;

		from.value = ( from.value - ( static_cast < uint64_t > ( after ) << 48 ) ) << shift;
		from.range = range << shift;
		from.held -= shift;

	}

	inline int32_t av1_take ( av1_bits& from, uint16_t* chances, int32_t count ) {

		if ( from.held < AV1_BITS_LEAST )
			av1_bits_fill ( from );

		uint32_t value = static_cast < uint32_t > ( from.value >> 48 );
		uint32_t range = from.range >> 8;
		uint32_t before = from.range;
		uint32_t after = from.range;
		int32_t found = -1;

		do {

			found++;
			before = after;
			after = ( ( range * ( ( 32768u - chances [ found ] ) >> 6 ) ) >> 1 ) + 4u * static_cast < uint32_t > ( count - found - 1 );

		} while ( value < after );

		av1_bits_drop ( from, before, after );

		if ( from.still )
			return found;

		int32_t seen = chances [ count ];
		int32_t rate = 3 + ( seen > 15 ? 1 : 0 ) + ( seen > 31 ? 1 : 0 ) + ( count > 3 ? 2 : 1 );

		for ( int32_t i = 0; i < found; i++ )
			chances [ i ] = static_cast < uint16_t > ( chances [ i ] - ( chances [ i ] >> rate ) );

		for ( int32_t i = found; i < count - 1; i++ )
			chances [ i ] = static_cast < uint16_t > ( chances [ i ] + ( ( 32768 - chances [ i ] ) >> rate ) );

		chances [ count ] = static_cast < uint16_t > ( seen + ( seen < 32 ? 1 : 0 ) );

		return found;

	}

	inline bool av1_flag ( av1_bits& from, uint16_t* chances ) {

		return av1_take ( from, chances, 2 ) != 0;

	}

	inline bool av1_flag_plain ( av1_bits& from, uint32_t chance ) {

		if ( from.held < AV1_BITS_LEAST )
			av1_bits_fill ( from );

		uint32_t edge = ( ( ( from.range >> 8 ) * ( chance >> 6 ) ) >> 1 ) + 4u;
		bool one = static_cast < uint32_t > ( from.value >> 48 ) < edge;

		av1_bits_drop ( from, one ? edge : from.range, one ? 0 : edge );

		return one;

	}

	inline uint32_t av1_bit ( av1_bits& from ) {

		return av1_flag_plain ( from, 16384 ) ? 1u : 0u;

	}

	int32_t av1_number ( av1_bits& from, int32_t count );

	int32_t av1_number_below ( av1_bits& from, int32_t most );

	int32_t av1_unfold ( int32_t near, int32_t value );

	int32_t av1_number_near ( av1_bits& from, int32_t low, int32_t high, int32_t step, int32_t near );

}