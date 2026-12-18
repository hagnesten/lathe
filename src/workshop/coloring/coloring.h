#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define COLORING_TONES 10

namespace workshop {

	enum class code_tone : uint8_t {

		PLAIN,
		KEYWORD,
		TYPE,
		FUNCTION,
		NUMBER,
		STRING,
		COMMENT,
		DIRECTIVE,
		SPACE_NAME,
		MARK

	};

	struct code_run {

		int32_t from = 0;
		int32_t to = 0;
		code_tone tone = code_tone::PLAIN;

	};

	struct code_line {

		stock::list < code_run > runs;

	};

	void coloring_lines ( const stock::list < stock::text >& lines, const stock::list < stock::text >* types, stock::list < code_line >& out );

	bool coloring_line ( const stock::text& line, bool in_comment, const stock::list < stock::text >* types, code_line& out );

	void coloring_add ( code_line& out, int32_t from, int32_t to, code_tone tone );

	bool coloring_listed ( const char* const* words, int32_t count, const char* letters, int32_t size );

	bool coloring_keyword ( const char* letters, int32_t size );

	bool coloring_builtin ( const char* letters, int32_t size );

	bool coloring_known ( const stock::list < stock::text >* types, const char* letters, int32_t size );

	void coloring_color ( code_tone tone, bool dark, float* out );

	bool coloring_name_first ( char letter );

	bool coloring_name_letter ( char letter );

}