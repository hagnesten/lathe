#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"
#include "ink/svg/svg.h"

#define SVG_PARTS_MASK_FROM -0.1f
#define SVG_PARTS_MASK_SIZE 1.2f
#define SVG_PARTS_DEEP_MOST 8
#define SVG_PARTS_TILES_MOST 1024
#define SVG_PARTS_SHEET_BYTES 268435456ll
#define SVG_PARTS_MARKERS_MOST 4096

namespace ink {

	struct svg_corner {

		fonts::point at;
		fonts::point in;
		fonts::point out;

	};

	fonts::extent svg_parts_extent ( const svg_reader& reader, int32_t first, const fonts::placement& where );

	int32_t svg_parts_box ( svg_reader& reader, float x, float y, float width, float height, const fonts::placement& where );

	bool svg_parts_measured ( const svg_reader& reader, int32_t node, const char* name, bool fallback );

	int32_t svg_parts_region ( svg_reader& reader, int32_t node, const char* units, const fonts::extent& box, const fonts::placement& where );

	void svg_parts_mask ( svg_reader& reader, int32_t node, const fonts::extent& box, const fonts::placement& where, int32_t depth );

	bool svg_parts_data ( const char* link, stock::list < uint8_t >& out );

	void svg_parts_levels ( const image::picture& from, sheet& out );

	int32_t svg_parts_sheet ( svg_reader& reader, int32_t node );

	void svg_parts_picture ( svg_reader& reader, int32_t node, const fonts::placement& where, float opacity );

	bool svg_parts_pattern ( svg_reader& reader, int32_t node, const path& line, const fonts::placement& where, paint& out );

	fonts::point svg_parts_unit ( float x, float y );

	void svg_parts_corners ( const path& line, stock::list < svg_corner >& out );

	void svg_parts_markers ( svg_reader& reader, const path& line, const fonts::placement& where, const svg_look& look, int32_t depth );

	void svg_parts_marker ( svg_reader& reader, int32_t node, const svg_corner& corner, bool first, const fonts::placement& where, const svg_look& look, int32_t depth );

}