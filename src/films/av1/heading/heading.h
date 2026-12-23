#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/av1/state/state.h"
#include "films/bitwise/bitwise.h"

#define AV1_SHRINK_LEAST 9
#define AV1_WARP_TERM_BITS 12
#define AV1_WARP_TERM_PLACES 15
#define AV1_WARP_SHIFT_BITS 12
#define AV1_WARP_SHIFT_PLACES 6
#define AV1_WARP_ONLY_BITS 9
#define AV1_WARP_ONLY_PLACES 3
#define AV1_WARP_PLACES 16
#define AV1_SMOOTH_MOST 63

namespace films {

	bool av1_head_read ( av1_decoder& of, flat_bits& from, stock::text& why );

	bool av1_head_repeat ( av1_decoder& of, flat_bits& from, stock::text& why );

	bool av1_head_refs ( av1_decoder& of, flat_bits& from, stock::text& why );

	void av1_head_refs_guess ( av1_decoder& of, int32_t last, int32_t golden );

	int32_t av1_head_ref_find ( const int32_t* orders, bool* used, int32_t middle, bool after, bool latest );

	void av1_head_size ( av1_decoder& of, flat_bits& from );

	void av1_head_shrink ( av1_decoder& of, flat_bits& from );

	void av1_head_shown_size ( flat_bits& from );

	bool av1_head_tiles ( av1_decoder& of, flat_bits& from, stock::text& why );

	int32_t av1_log_to ( int32_t from, int32_t to );

	void av1_head_quant ( av1_decoder& of, flat_bits& from );

	int32_t av1_head_quant_step ( flat_bits& from );

	void av1_head_segments ( av1_decoder& of, flat_bits& from );

	void av1_head_steps ( av1_decoder& of, flat_bits& from );

	void av1_head_smooth ( av1_decoder& of, flat_bits& from );

	void av1_head_dering ( av1_decoder& of, flat_bits& from );

	void av1_head_mend ( av1_decoder& of, flat_bits& from );

	void av1_head_skip_pairs ( av1_decoder& of, flat_bits& from );

	void av1_head_warps ( av1_decoder& of, flat_bits& from );

	int32_t av1_head_warp_term ( const av1_decoder& of, flat_bits& from, av1_warp_kind kind, int32_t ref, int32_t which );

	int32_t av1_head_near ( flat_bits& from, int32_t low, int32_t high, int32_t near );

	bool av1_head_grain ( av1_decoder& of, flat_bits& from, stock::text& why );

	int32_t av1_segment_quant ( const av1_decoder& of, int32_t segment, int32_t base );

}