#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/view/view.h"
#include "fonts/outline/path/path.h"

#define GLYF_DEPTH_MOST 8
#define GLYF_POINTS_MOST 262144
#define GLYF_ON_CURVE 0x01
#define GLYF_X_SHORT 0x02
#define GLYF_Y_SHORT 0x04
#define GLYF_REPEAT 0x08
#define GLYF_X_SAME 0x10
#define GLYF_Y_SAME 0x20
#define GLYF_ARGS_WORDS 0x0001
#define GLYF_ARGS_XY 0x0002
#define GLYF_HAS_SCALE 0x0008
#define GLYF_MORE_PARTS 0x0020
#define GLYF_HAS_XY_SCALE 0x0040
#define GLYF_HAS_MATRIX 0x0080
#define GLYF_SCALED_OFFSET 0x0800
#define GLYF_UNSCALED_OFFSET 0x1000

namespace fonts {

	struct glyf_source {

		view loca;
		view glyf;
		bool long_offsets = false;
		int32_t glyph_count = 0;

	};

	struct glyf_point {

		float x = 0.0f;
		float y = 0.0f;
		bool on = false;

	};

	struct glyf_shape {

		stock::list < glyf_point > points;
		stock::list < int32_t > ends;

	};

	bool glyf_range ( const glyf_source& source, uint32_t glyph, view& out );

	bool glyf_box ( const glyf_source& source, uint32_t glyph, int32_t* box );

	bool glyf_simple ( const view& data, glyf_shape& into );

	bool glyf_points ( const glyf_source& source, uint32_t glyph, int32_t depth, glyf_shape& into );

	void glyf_contours ( const glyf_shape& shape, outline& out );

	bool glyf_outline ( const glyf_source& source, uint32_t glyph, outline& out );

}