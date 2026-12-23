#pragma once

#include "stock/essentials/integers/integers.h"
#include "image/webp/lossy/lossy.h"

namespace image {

	struct webp_limits {

		int32_t outer = 0;
		int32_t inner = 0;
		int32_t beside = 0;
		int32_t busy = 0;

	};

	void webp_soften ( webp_frame& frame );

	webp_limits webp_limits_of ( const webp_frame& frame, const webp_square& square );

	webp_limits webp_limits_at ( int32_t level, int32_t sharpness );

	void webp_soften_edges ( webp_plane& plane, int32_t x, int32_t y, int32_t side, const webp_limits& limits, bool simple, bool inside );

	void webp_soften_line ( uint8_t* at, int32_t across, int32_t along, int32_t count, int32_t limit, const webp_limits& limits, bool simple, bool square_edge );

	bool webp_line_smooth ( const uint8_t* at, int32_t across, int32_t limit, const webp_limits& limits, bool simple );

	int32_t webp_pull ( uint8_t* at, int32_t across, bool wide );

	void webp_shift_pair ( uint8_t& before, uint8_t& after, int32_t amount );

	int32_t webp_signed ( uint8_t value );

	int32_t webp_held ( int32_t value );

}