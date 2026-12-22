#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/webp/lossy/lossy.h"

namespace image {

	enum class webp_block_mode : int32_t {

		FLAT,
		SLOPE,
		DOWN,
		ACROSS,
		DOWN_LEFT,
		DOWN_RIGHT,
		STEEP_RIGHT,
		STEEP_LEFT,
		SHALLOW_DOWN,
		SHALLOW_UP

	};

	webp_block_mode webp_block_mode_read ( webp_odds& in, const uint8_t* odds );

	void webp_draw_luma ( webp_frame& frame, int32_t x, int32_t y, webp_mode mode, const uint8_t* modes, const int16_t* values );

	void webp_draw_chroma ( webp_plane& plane, int32_t x, int32_t y, webp_mode mode, const int16_t* values );

	void webp_guess_square ( webp_plane& plane, int32_t x, int32_t y, int32_t side, webp_mode mode );

	void webp_guess_block ( uint8_t* to, int32_t stride, const uint8_t* right, webp_block_mode mode );

	uint8_t webp_blend_two ( const uint8_t* edge );

	uint8_t webp_blend_three ( const uint8_t* edge );

	void webp_add_block ( const int16_t* values, uint8_t* to, int32_t stride );

	void webp_spread_means ( const int16_t* means, int16_t* values );

}