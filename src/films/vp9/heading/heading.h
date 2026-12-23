#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/bitwise/bitwise.h"
#include "films/vp9/state/state.h"

#define VP9_MARK 2
#define VP9_SYNC 0x498342u
#define VP9_SPACE_RGB 7
#define VP9_CHANGED 252

namespace films {

	bool vp9_head_read ( vp9_decoder& of, const uint8_t* bytes, int64_t size, int64_t& used, stock::text& why );

	bool vp9_head_colors ( vp9_decoder& of, flat_bits& from, stock::text& why );

	void vp9_head_size ( vp9_decoder& of, flat_bits& from );

	void vp9_head_shown_size ( flat_bits& from );

	void vp9_head_fresh ( vp9_decoder& of );

	void vp9_head_smooth ( vp9_decoder& of, flat_bits& from );

	void vp9_head_quant ( vp9_decoder& of, flat_bits& from );

	void vp9_head_segments ( vp9_decoder& of, flat_bits& from );

	void vp9_head_tiles ( vp9_decoder& of, flat_bits& from );

	bool vp9_changes_read ( vp9_decoder& of, const uint8_t* bytes, int64_t size, stock::text& why );

	void vp9_change ( vp9_bits& from, uint8_t& chance );

	void vp9_change_list ( vp9_bits& from, uint8_t* chances, int32_t count );

	void vp9_change_moves ( vp9_bits& from, uint8_t* chances, int32_t count );

	void vp9_changes_references ( vp9_decoder& of, vp9_bits& from );

}