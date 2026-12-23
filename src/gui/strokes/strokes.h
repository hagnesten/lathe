#pragma once

#include "graphics/canvas/canvas.h"
#include "gui/nodes/nodes.h"

#define STROKES_GRID 16.0f
#define STROKES_COUNT 113

namespace gui {

	enum class stroke_kind : uint8_t {

		PATH,
		FRAME,
		SOLID,
		DOT

	};

	struct stroke {

		glyph shape = glyph::BLANK;
		stroke_kind kind = stroke_kind::PATH;
		float at [ 14 ] = { };
		int32_t points = 0;

	};

	extern const stroke strokes_table [ STROKES_COUNT ];

	void strokes_draw ( glyph shape, float x, float y, float size, const float* ink, graphics::canvas& paint );

}