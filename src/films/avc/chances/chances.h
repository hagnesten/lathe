#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/bits/bits.h"
#include "films/avc/tables/codes/codes.h"
#include "films/avc/tables/starts/starts.h"

#define AVC_CHANCE_STATE_MOST 62
#define AVC_CHANCE_BEYOND 16

namespace films {

	struct avc_chances {

		const uint8_t* bytes = nullptr;
		int64_t at = 0;
		int64_t size = 0;
		uint64_t value = 0;
		int32_t held = 0;
		uint32_t range = 510;
		bool over = false;
		uint8_t states [ AVC_CHANCES ] = { };

	};

	void avc_chances_begin ( avc_chances& to, int32_t set, int32_t quant );

	void avc_chances_open ( avc_chances& to, const avc_bits& from );

	void avc_chances_fill ( avc_chances& from );

	bool avc_chances_last ( avc_chances& from );

	int64_t avc_chances_place ( const avc_chances& from );

	inline bool avc_bin ( avc_chances& from, int32_t which ) {

		uint8_t& state = from.states [ which ];
		uint32_t low = avc_ranges [ state >> 1 ] [ ( from.range >> 6 ) & 3 ];
		bool likely = ( state & 1 ) != 0;

		if ( from.held < 16 )
			avc_chances_fill ( from );

		from.range -= low;

		uint64_t edge = static_cast < uint64_t > ( from.range ) << 55;

		if ( from.value < edge ) {

			if ( ( state >> 1 ) < AVC_CHANCE_STATE_MOST )
				state = static_cast < uint8_t > ( state + 2 );

			if ( from.range < 256 ) {

				from.range <<= 1;
				from.value <<= 1;
				from.held--;

			}

			return likely;

		}

		from.value -= edge;
		from.range = low;

		int32_t shift = __builtin_clz ( low ) - 23;

		from.range <<= shift;
		from.value <<= shift;
		from.held -= shift;
		state = static_cast < uint8_t > ( ( avc_lower [ state >> 1 ] << 1 ) | ( ( state >> 1 ) == 0 ? !likely : likely ) );

		return !likely;

	}

	inline bool avc_even_bin ( avc_chances& from ) {

		if ( from.held < 16 )
			avc_chances_fill ( from );

		uint64_t edge = static_cast < uint64_t > ( from.range ) << 54;
		bool made = from.value >= edge;

		if ( made )
			from.value -= edge;

		from.value <<= 1;
		from.held--;

		return made;

	}

}