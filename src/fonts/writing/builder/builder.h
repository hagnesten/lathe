#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "fonts/outline/path/path.h"

#define BUILDER_DEPTH_MOST 8

namespace fonts {

	struct builder_point {

		int32_t x = 0;
		int32_t y = 0;
		bool on = true;

	};

	struct builder_part {

		uint32_t glyph = 0;
		int32_t dx = 0;
		int32_t dy = 0;
		float scale = 1.0f;

	};

	struct builder_glyph {

		stock::list < builder_point > points;
		stock::list < int32_t > ends;
		stock::list < builder_part > parts;
		int32_t advance = 0;

	};

	struct builder_code {

		uint32_t code = 0;
		uint32_t glyph = 0;

	};

	struct builder_pair {

		uint32_t left = 0;
		uint32_t right = 0;
		int32_t value = 0;

	};

	struct builder_table {

		uint32_t name = 0;
		stock::list < uint8_t > bytes;

	};

	struct builder_box {

		int32_t x_least = 0;
		int32_t y_least = 0;
		int32_t x_most = 0;
		int32_t y_most = 0;
		bool any = false;

	};

	struct font_builder {

		stock::list < builder_glyph > glyphs;
		stock::list < builder_code > codes;
		stock::list < builder_pair > kerning;
		stock::list < builder_table > extra;
		stock::text family;
		stock::text style;
		int32_t units_per_em = 1000;
		int32_t ascender = 800;
		int32_t descender = -200;
		int32_t line_gap = 90;
		int32_t weight = 400;
		bool cff = false;
		bool long_offsets = false;

	};

	void builder_u8 ( stock::list < uint8_t >& out, uint32_t value );

	void builder_u16 ( stock::list < uint8_t >& out, uint32_t value );

	void builder_u32 ( stock::list < uint8_t >& out, uint32_t value );

	void builder_set_u16 ( stock::list < uint8_t >& out, int32_t at, uint32_t value );

	void builder_set_u32 ( stock::list < uint8_t >& out, int32_t at, uint32_t value );

	void builder_pad ( stock::list < uint8_t >& out, int32_t multiple );

	int32_t builder_power ( int32_t count );

	int32_t builder_log ( int32_t count );

	int32_t builder_add_glyph ( font_builder& font, int32_t advance );

	void builder_rectangle ( builder_glyph& glyph, int32_t x_least, int32_t y_least, int32_t x_most, int32_t y_most );

	void builder_contour ( builder_glyph& glyph, const builder_point* points, int32_t count );

	void builder_map ( font_builder& font, uint32_t code, uint32_t glyph );

	void builder_kern ( font_builder& font, uint32_t left, uint32_t right, int32_t value );

	void builder_table_add ( font_builder& font, uint32_t name, const stock::list < uint8_t >& bytes );

	builder_box builder_bounds ( const font_builder& font, uint32_t glyph, int32_t depth );

	bool builder_outline ( const font_builder& font, uint32_t glyph, int32_t depth, float scale, float dx, float dy, outline& out );

	void builder_head ( const font_builder& font, builder_box all, stock::list < uint8_t >& out );

	void builder_hhea ( const font_builder& font, builder_box all, stock::list < uint8_t >& out );

	void builder_maxp ( const font_builder& font, stock::list < uint8_t >& out );

	void builder_os2 ( const font_builder& font, stock::list < uint8_t >& out );

	void builder_name ( const font_builder& font, stock::list < uint8_t >& out );

	void builder_cmap ( const font_builder& font, stock::list < uint8_t >& out );

	void builder_hmtx ( const font_builder& font, stock::list < uint8_t >& out );

	void builder_post ( stock::list < uint8_t >& out );

	void builder_kern_table ( const font_builder& font, stock::list < uint8_t >& out );

	void builder_glyf ( const font_builder& font, stock::list < uint8_t >& glyf, stock::list < uint8_t >& loca );

	void builder_cff_number ( stock::list < uint8_t >& out, float value );

	void builder_cff_index ( stock::list < uint8_t >& out, const stock::list < stock::list < uint8_t > >& items );

	void builder_cff_char_string ( const outline& shape, int32_t advance, stock::list < uint8_t >& code, stock::list < stock::list < uint8_t > >& subrs );

	bool builder_cff_table ( const font_builder& font, stock::list < uint8_t >& out );

	uint32_t builder_sum ( const stock::list < uint8_t >& bytes, int32_t from, int32_t amount );

	void builder_file ( stock::list < builder_table >& tables, bool cff, stock::list < uint8_t >& out );

	bool builder_write ( const font_builder& font, stock::list < uint8_t >& out );

	bool builder_collection ( const stock::list < stock::list < uint8_t > >& fonts, stock::list < uint8_t >& out );

}