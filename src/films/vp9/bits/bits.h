#pragma once
#include "stock/essentials/integers/integers.h"

#define VP9_BITS_LEAST 8
#define VP9_BITS_BEYOND 9

namespace films {

	struct vp9_flat {

		const uint8_t* bytes = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		bool over = false;

	};

	struct vp9_bits {

		const uint8_t* at = nullptr;
		const uint8_t* end = nullptr;
		uint64_t value = 0;
		int32_t held = 0;
		int32_t beyond = 0;
		uint32_t range = 255;
		bool over = false;

	};

	uint32_t vp9_flat_take ( vp9_flat& from, int32_t count );

	int32_t vp9_flat_signed ( vp9_flat& from, int32_t count );

	void vp9_bits_fill ( vp9_bits& from );

	bool vp9_bits_open ( vp9_bits& from, const uint8_t* bytes, int64_t size );

	inline bool vp9_take ( vp9_bits& from, uint32_t chance ) {

		uint32_t split = 1 + ( ( ( from.range - 1 ) * chance ) >> 8 );

		if ( from.held < VP9_BITS_LEAST )
			vp9_bits_fill ( from );

		uint64_t edge = static_cast < uint64_t > ( split ) << 56;
		bool one = from.value >= edge;

		if ( one ) {

			from.range -= split;
			from.value -= edge;

		} else
			from.range = split;

		int32_t shift = __builtin_clz ( from.range ) - 24;

		from.range <<= shift;
		from.value <<= shift;
		from.held -= shift;

		return one;

	}

	uint32_t vp9_take_number ( vp9_bits& from, int32_t count );

	int32_t vp9_take_tree ( vp9_bits& from, const int8_t* tree, const uint8_t* chances );

}