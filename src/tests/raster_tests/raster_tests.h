#pragma once

#include "tests/suite/suite.h"
#include "fonts/raster/coverage/coverage.h"

namespace tests {

	void raster_square ( fonts::outline& shape, float x0, float y0, float x1, float y1, bool clockwise );

	void raster_plain ( const fonts::outline& shape, int32_t width, int32_t height, stock::list < uint8_t >& out );

	void raster_covers_whole_pixels_exactly ( check& report );

	void raster_splits_pixels_by_area ( check& report );

	void raster_fills_by_winding ( check& report );

	void raster_places_a_glyph_bitmap ( check& report );

	void raster_tests ( suite& into );

}