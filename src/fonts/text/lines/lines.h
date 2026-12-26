#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/characters/wrapping/wrapping.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"
#include "fonts/text/layout/layout.h"

#define LINES_JOINER 0x200D

namespace fonts {

	struct line_piece {

		uint32_t glyph = 0;
		int32_t code = 0;
		int32_t held_by = -1;
		int32_t spare = 0;
		float x = 0.0f;
		float y = 0.0f;
		float advance = 0.0f;
		float at = 0.0f;

	};

	struct text_line {

		int32_t from = 0;
		int32_t shown = 0;
		int32_t to = 0;
		int32_t base = 0;

	};

	struct text_lines {

		const face* font = nullptr;
		float size = 0.0f;
		stock::list < uint32_t > codes;
		stock::list < int32_t > offsets;
		stock::list < int32_t > spares;
		stock::list < uint8_t > levels;
		stock::list < stock::wrap_place > places;
		stock::list < line_piece > pieces;
		stock::list < text_line > lines;

	};

	bool lines_needed ( const char* letters, int32_t amount );

	void lines_read ( const char* letters, int32_t amount, text_lines& out );

	void lines_pick_fonts ( text_lines& of );

	uint32_t lines_script ( const text_lines& of, int32_t from, int32_t to );

	int32_t lines_run_end ( const text_lines& of, int32_t from, int32_t to, uint32_t script );

	void lines_shape ( text_lines& of, int32_t from, int32_t to, uint32_t script );

	void lines_end ( text_lines& of, int32_t from, int32_t to, int32_t base );

	void lines_fit ( text_lines& of, int32_t from, int32_t base, float wrap );

	void lines_place ( text_lines& of, const text_line& line, float baseline, text_layout& out );

	void lines_layout ( const face& font, const char* letters, int32_t amount, const text_style& style, text_layout& out );

}