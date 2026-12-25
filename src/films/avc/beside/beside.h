#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

#define AVC_LEFT 0
#define AVC_ABOVE 1
#define AVC_ABOVE_RIGHT 2
#define AVC_ABOVE_LEFT 3

namespace films {

	void avc_beside_find ( const avc_decoder& of, avc_walk& in );

	avc_spot avc_beside ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t wide, int32_t high );

	avc_spot avc_beside_mixed ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y, int32_t wide, int32_t high );

	inline int32_t avc_block_x ( int32_t block ) {

		return ( block & 1 ) + ( ( block >> 1 ) & 2 );

	}

	inline int32_t avc_block_y ( int32_t block ) {

		return ( ( block >> 1 ) & 1 ) + ( ( block >> 2 ) & 2 );

	}

	inline int32_t avc_block_at ( int32_t x, int32_t y ) {

		return ( x & 1 ) | ( ( y & 1 ) << 1 ) | ( ( x & 2 ) << 1 ) | ( ( y & 2 ) << 2 );

	}

}