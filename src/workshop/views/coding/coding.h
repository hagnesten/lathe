#pragma once

#include "workshop/declaring/declaring.h"
#include "workshop/shell/shell.h"

#define CODING_WIDTH 280.0f
#define CODING_ROWS 14
#define CODING_TRAIL_MOST 64

namespace workshop {

	enum class coding_act : int32_t {

		DEFINITION,
		DECLARATION,
		REFERENCES,
		BACK,
		PAIR,
		CUT,
		COPY,
		PASTE,
		SELECT_ALL,
		COMMENT,
		DUPLICATE,
		FIND,
		SUGGEST,
		OUTSIDE

	};

	struct coding_row {

		coding_act act = coding_act::COPY;
		const char* words = "";
		const char* keys = "";
		gui::glyph shape = gui::glyph::BLANK;
		bool first = false;

	};

	void views_coding_open ( shell& made, text_document& doc, text_spot spot );

	void views_coding_menu ( shell& made );

	bool views_coding_ready ( const shell& made, const text_document& doc, coding_act act );

	void views_coding_run ( shell& made, coding_act act );

	void views_coding_go ( shell& made, declared_kind wanted );

	void views_coding_back ( shell& made );

	void views_coding_remember ( shell& made );

	bool views_coding_pair ( const stock::text& path, stock::text& out );

	void views_coding_land ( shell& made, const stock::text& path, int32_t line, int32_t column, int32_t size );

	void views_coding_color ( const shell& made, code_tone tone, float* out );

}