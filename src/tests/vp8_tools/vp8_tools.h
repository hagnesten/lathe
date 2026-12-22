#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/webp/lossy/lossy.h"

namespace tests {

	struct vp8_moved {

		int32_t row = 0;
		int32_t column = 0;
		bool moved = false;

	};

	struct vp8_reader {

		image::webp_frame frame;
		image::webp_plane before [ 3 ];
		stock::list < vp8_moved > moves;
		int32_t moved_squares = 0;
		int32_t drawn_squares = 0;

		bool read ( const stock::list < uint8_t >& bytes );

		bool read_whole ( const stock::list < uint8_t >& bytes );

		bool read_change ( const stock::list < uint8_t >& bytes );

		void square ( int32_t x, int32_t y, int32_t skip_odds, int32_t moved_odds );

		vp8_moved vector ( int32_t x, int32_t y );

		int32_t vector_part ( const uint8_t* odds );

		void draw ( int32_t plane, int32_t left, int32_t top, int32_t side, int32_t row, int32_t column );

		void soften ( );

	};

	int32_t vp8_sample ( const image::webp_plane& from, int32_t x, int32_t y );

}