#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "fonts/file/view/view.h"
#include "fonts/file/cmap/cmap.h"
#include "fonts/file/cff/cff.h"
#include "fonts/file/glyf/glyf.h"
#include "fonts/outline/path/path.h"

#define FACE_TABLES_MOST 1024
#define FACE_NAME_FAMILY 1
#define FACE_NAME_STYLE 2
#define FACE_NAME_FULL 4
#define FACE_NAME_POSTSCRIPT 6
#define FACE_NAME_TYPOGRAPHIC_FAMILY 16
#define FACE_NAME_TYPOGRAPHIC_STYLE 17
#define FACE_USE_TYPO_METRICS 0x0080
#define FACE_ITALIC 0x0001
#define FACE_BOLD 0x0020

namespace fonts {

	struct spare_fonts;

	struct glyph_metrics {

		int32_t advance = 0;
		int32_t left_bearing = 0;
		int32_t vertical_advance = 0;
		int32_t top_bearing = 0;

	};

	struct face {

		view file;
		view head;
		view hhea;
		view maxp;
		view os2;
		view names;
		view cmap;
		view hmtx;
		view loca;
		view glyf;
		view cff;
		view kern;
		view post;
		view vhea;
		view vmtx;
		view gsub;
		view gpos;
		view gdef;
		view colr;
		view cpal;
		view sbix;
		view cbdt;
		view cblc;
		cmap_table map;
		cff_font charstrings;
		glyf_source glyphs;
		spare_fonts* spares = nullptr;
		int32_t units_per_em = 0;
		int32_t glyph_count = 0;
		int32_t horizontal_count = 0;
		int32_t vertical_count = 0;
		int32_t ascender = 0;
		int32_t descender = 0;
		int32_t line_gap = 0;
		int32_t x_height = 0;
		int32_t cap_height = 0;
		int32_t x_least = 0;
		int32_t y_least = 0;
		int32_t x_most = 0;
		int32_t y_most = 0;
		int32_t weight = 400;
		int32_t underline_position = 0;
		int32_t underline_thickness = 0;
		float italic_angle = 0.0f;
		bool italic = false;
		bool bold = false;
		bool fixed_pitch = false;
		bool has_cff = false;

	};

	uint32_t face_version ( const view& file, int64_t at );

	int32_t face_count ( const view& file );

	view face_table ( const view& file, int64_t directory, uint32_t name );

	bool face_open ( const view& file, int32_t index, face& out );

	const char* face_problem ( const view& file );

	uint32_t face_glyph ( const face& font, uint32_t code, uint32_t selector = 0 );

	glyph_metrics face_glyph_metrics ( const face& font, uint32_t glyph );

	bool face_outline ( const face& font, uint32_t glyph, outline& out );

	int32_t face_kerning ( const face& font, uint32_t left, uint32_t right );

	int32_t face_name_score ( int32_t platform, int32_t encoding, int32_t language );

	stock::text face_name ( const face& font, int32_t id );

	stock::text face_family ( const face& font );

	stock::text face_style ( const face& font );

}