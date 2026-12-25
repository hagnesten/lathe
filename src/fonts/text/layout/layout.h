#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/characters/wrapping/wrapping.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"

namespace fonts {

	struct placed_glyph {

		uint32_t glyph = 0;
		float x = 0.0f;
		float y = 0.0f;
		int32_t cluster = 0;

	};

	struct text_style {

		float size = 16.0f;
		float line_spacing = 1.0f;
		float wrap = 0.0f;

	};

	struct text_layout {

		stock::list < placed_glyph > glyphs;
		float width = 0.0f;
		float height = 0.0f;
		float ascent = 0.0f;
		float line_height = 0.0f;
		int32_t lines = 0;

	};

	void layout_places ( const char* letters, int32_t amount, stock::list < stock::wrap_place >& out );

	void layout_text ( const face& font, const char* letters, int32_t amount, const text_style& style, text_layout& out );

}