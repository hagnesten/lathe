#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/file/face/face.h"
#include "fonts/text/layout/layout.h"

namespace workshop {

	struct line_span {

		bool plain = true;
		float advance = 0.0f;
		fonts::text_layout layout;
		stock::list < int32_t > shown;

	};

	bool spanning_plain ( const stock::text& line );

	void spanning_line ( const fonts::face* font, float size, float advance, const stock::text& line, line_span& out );

	float spanning_x ( const line_span& of, const stock::text& line, int32_t column );

	int32_t spanning_column ( const line_span& of, const stock::text& line, float x );

	void spanning_strips ( const line_span& of, const stock::text& line, int32_t from, int32_t to, stock::list < fonts::text_strip >& out );

	void spanning_part ( const line_span& of, int32_t from, int32_t to, fonts::text_layout& out );

}