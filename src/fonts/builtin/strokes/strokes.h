#pragma once

#include "stock/essentials/integers/integers.h"
#include "fonts/outline/path/path.h"

#define STROKES_FIRST 33
#define STROKES_COUNT 94
#define STROKES_MORE 48
#define STROKES_MARKS 8
#define STROKES_MIXED 58
#define STROKES_EM 28.0f
#define STROKES_BASE 8.0f
#define STROKES_MARK_MIDDLE 8.0f
#define STROKES_MARK_RISE 6.0f
#define STROKES_STEPS 8
#define STROKES_GAP 0.28f

namespace fonts {

	struct stroke_letter {

		uint32_t code = 0;
		const char* lines = nullptr;

	};

	struct stroke_mixed {

		uint32_t code = 0;
		uint32_t letter = 0;
		int32_t mark = 0;

	};

	extern const char* const stroke_letters [ STROKES_COUNT ];

	extern const stroke_letter stroke_more [ STROKES_MORE ];

	extern const char* const stroke_marks [ STROKES_MARKS ];

	extern const stroke_mixed stroke_mixes [ STROKES_MIXED ];

	int32_t strokes_digit ( char letter );

	const char* strokes_find ( uint32_t code );

	void strokes_lines ( const char* lines, float right, float up, flat& out );

	bool strokes_letter ( uint32_t code, flat& out, float& wide );

}