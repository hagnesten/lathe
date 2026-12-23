#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp8/state/state.h"

#define VP8_REACH_BEFORE 2
#define VP8_REACH_AFTER 3
#define VP8_REACH 21

namespace films {

	extern const int16_t vp8_plain_taps [ MOTION_WHOLE ] [ MOTION_TAPS ];

	void vp8_square_draw ( vp8_decoder& of, int32_t x, int32_t y );

	void vp8_square_guess ( vp8_decoder& of, const vp8_square& from, int32_t x, int32_t y );

	vp8_move vp8_chroma_move ( const vp8_square& from, int32_t block, bool whole );

	void vp8_predict ( const image::webp_plane& from, int32_t x, int32_t y, int32_t side, const vp8_move& by, bool plain, uint8_t* to, int32_t stride );

	void vp8_sift ( const uint8_t* from, int32_t along, int32_t stride, int32_t width, int32_t height, const int16_t* taps, uint8_t* to, int32_t to_stride );

	void vp8_square_soften ( vp8_decoder& of, int32_t x, int32_t y );

	int32_t vp8_soften_level ( const vp8_decoder& of, const vp8_square& square, int32_t segment );

}