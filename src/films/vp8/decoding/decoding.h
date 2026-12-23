#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/vp8/state/state.h"
#include "jobs/pool/pool.h"

#define VP8_GRAIN 2
#define VP8_LAG 2

namespace films {

	vp8_decoder* vp8_open ( );

	void vp8_close ( vp8_decoder* of );

	const raw_picture* vp8_decode ( vp8_decoder& of, const uint8_t* bytes, int64_t size, jobs::pool& on, stock::text& why );

	void vp8_room_make ( vp8_decoder& of );

	bool vp8_squares_read ( vp8_decoder& of, stock::text& why );

	void vp8_square_read ( vp8_decoder& of, int32_t x, int32_t y );

	void vp8_square_inside ( vp8_decoder& of, int32_t x, vp8_square& out );

	void vp8_frame_end ( vp8_decoder& of );

	void vp8_picture_take ( const image::webp_frame& frame, const image::webp_plane* from, raw_picture& to );

}