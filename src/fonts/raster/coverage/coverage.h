#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/outline/path/path.h"
#include "fonts/file/face/face.h"

#define RASTER_TOLERANCE 0.05f

namespace fonts {

	struct coverage {

		int32_t width = 0;
		int32_t height = 0;
		int32_t left = 0;
		int32_t top = 0;
		stock::list < uint8_t > values;

	};

	struct raster_work {

		stock::list < float > cells;
		outline shape;
		flat lines;

	};

	void raster_segment ( float* cells, int32_t stride, int32_t height, point from, point to );

	void raster_flat ( const flat& shape, int32_t width, int32_t height, raster_work& work, uint8_t* out );

	bool raster_outline ( const outline& shape, float scale, float shift_x, raster_work& work, coverage& out );

	bool raster_glyph ( const face& font, uint32_t glyph, float pixels_per_em, float shift_x, raster_work& work, coverage& out );

}