#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/webp/lossy/lossy.h"
#include "jobs/pool/pool.h"

#define PLANES_BORDER 24
#define PLANES_GRAIN 16

namespace video {

	struct plane {

		stock::list < uint8_t > pixels;
		int32_t width = 0;
		int32_t height = 0;
		int32_t stride = 0;

		void create ( int32_t wide, int32_t high );

		uint8_t* place ( int32_t x, int32_t y );

		const uint8_t* place ( int32_t x, int32_t y ) const;

	};

	void planes_colors ( const uint8_t* rgba, int32_t width, int32_t height, jobs::pool& on, plane* out );

	void planes_colors_row ( const uint8_t* rgba, int32_t width, int32_t height, int32_t row, plane* out );

	void planes_keep ( const image::webp_plane& from, jobs::pool& on, plane& out );

}