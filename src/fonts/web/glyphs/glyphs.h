#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/view/view.h"

#define WEB_GLYPH_STREAMS 7
#define WEB_GLYPH_POINTS_MOST 65535
#define WEB_PART_WORDS 0x0001
#define WEB_PART_SCALE 0x0008
#define WEB_PART_MORE 0x0020
#define WEB_PART_SCALES 0x0040
#define WEB_PART_TURN 0x0080
#define WEB_PART_TAUGHT 0x0100

namespace fonts {

	struct web_stream {

		view from;
		int64_t at = 0;
		bool cut = false;

		uint32_t u8 ( );

		uint32_t u16 ( );

		uint32_t u32 ( );

		uint32_t few ( );

		uint32_t packed ( );

		view take ( int64_t amount );

	};

	struct web_point {

		int32_t x = 0;
		int32_t y = 0;
		bool on = false;

	};

	struct web_glyphs {

		web_stream contours;
		web_stream counts;
		web_stream flags;
		web_stream points;
		web_stream parts;
		web_stream boxes;
		web_stream taught;
		view boxed;
		view overlapping;
		int32_t count = 0;
		stock::list < uint8_t > glyf;
		stock::list < uint8_t > loca;
		stock::list < int32_t > lefts;
		stock::list < web_point > outline;

	};

	void web_point_read ( web_glyphs& made, web_point& at );

	bool web_glyph_box ( web_glyphs& made, int32_t glyph );

	bool web_glyph_parts ( web_glyphs& made );

	void web_glyph_points ( web_glyphs& made, bool overlaps );

	bool web_glyph_shape ( web_glyphs& made, int32_t glyph, int32_t contours );

	bool web_glyphs_read ( const view& from, web_glyphs& made );

	bool web_widths_read ( const view& from, const stock::list < int32_t >& lefts, int32_t wide, stock::list < uint8_t >& out );

}