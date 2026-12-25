#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/moving/moving.h"
#include "films/avc/state/state.h"

#define AVC_PLAIN_PATTERN 47

namespace films {

	struct avc_split {

		int32_t ways = 0;
		int32_t wide = 8;
		int32_t high = 8;

	};

	extern const uint8_t avc_ways [ 9 ] [ 2 ];

	extern const avc_split avc_splits [ 2 ] [ 13 ];

	void avc_slice_walk ( avc_decoder& of, int32_t slice, const avc_bits& bits );

	int32_t avc_group_at ( const avc_decoder& of, int32_t place );

	int32_t avc_place_next ( const avc_decoder& of, int32_t place, int32_t count );

	bool avc_square_place ( avc_decoder& of, avc_walk& in, int32_t place, int32_t low );

	bool avc_square_step ( avc_decoder& of, avc_walk& in );

	bool avc_square_skips ( avc_decoder& of, avc_walk& in );

	void avc_square_peek ( avc_decoder& of, avc_walk& in );

	void avc_square_skip ( avc_decoder& of, avc_walk& in );

	void avc_square_read ( avc_decoder& of, avc_walk& in );

	void avc_square_plain ( avc_decoder& of, avc_walk& in );

	void avc_square_modes ( avc_decoder& of, avc_walk& in );

	int32_t avc_mode_beside ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y );

	void avc_square_whole ( avc_decoder& of, avc_walk& in, int32_t kind );

	bool avc_square_parts ( avc_decoder& of, avc_walk& in, bool plain );

	int32_t avc_refs_most ( const avc_decoder& of, const avc_walk& in, int32_t list );

	void avc_square_move ( avc_decoder& of, avc_walk& in, int32_t list, int32_t x, int32_t y, const avc_split& size, avc_shape shape );

	void avc_square_settle ( const avc_decoder& of, avc_walk& in );

	int32_t avc_chroma_quant ( const avc_decoder& of, int32_t quant, int32_t which );

}