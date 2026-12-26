#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/formats/xml/xml.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"
#include "ink/drawing/drawing.h"
#include "ink/words/words.h"

#define SVG_DEPTH_MOST 64
#define SVG_ITEMS_MOST 65536
#define SVG_WALKS_MOST 524288
#define SVG_HEAD_MOST 4096
#define SVG_SIDE_MOST 16384.0f
#define SVG_PLAIN_SIDE 300.0f

namespace ink {

	enum class svg_choice : uint8_t {

		KIND,
		CLASS,
		ID

	};

	struct svg_rule {

		svg_choice by = svg_choice::KIND;
		stock::text who;
		stock::text name;
		stock::text value;

	};

	struct svg_look {

		stock::text fill;
		stock::text stroke;
		stock::text dashes;
		float ink [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float fill_strength = 1.0f;
		float stroke_strength = 1.0f;
		pen with;
		bool odd = false;
		bool cut_odd = false;
		bool hidden = false;
		stock::text markers [ 3 ];
		stock::text context [ 2 ];

	};

	struct svg_reader {

		stock::xml_document page;
		stock::table < stock::text, int32_t > named;
		stock::table < stock::text, int32_t > cuts;
		stock::list < svg_rule > rules;
		drawing* into = nullptr;
		float wide = 0.0f;
		float high = 0.0f;
		int32_t copies = 0;
		int32_t walked = 0;
		int32_t deep = 0;
		float reach = 0.0f;
		int64_t sheet_bytes = 0;
		drawing* whole = nullptr;
		stock::table < int32_t, int32_t > shown;

	};

	bool svg_is ( const uint8_t* bytes, int64_t size );

	bool svg_read ( const uint8_t* bytes, int64_t size, drawing& out, stock::text& why );

	bool svg_picture ( const uint8_t* bytes, int64_t size, int32_t side, image::picture& out, stock::text& why );

	void svg_fit ( const drawing& of, int32_t side, int32_t& width, int32_t& height );

	const char* svg_name ( const svg_reader& reader, int32_t node );

	const char* svg_attribute ( const svg_reader& reader, int32_t node, const char* name );

	void svg_gather ( svg_reader& reader );

	void svg_rules ( svg_reader& reader, const char* letters );

	void svg_rule_parts ( svg_reader& reader, const stock::text& choices, const stock::text& settings );

	bool svg_setting ( const char* settings, const char* name, stock::text& out );

	bool svg_value ( const svg_reader& reader, int32_t node, const char* name, stock::text& out );

	void svg_leave_out ( svg_reader& reader, const char* what );

	float svg_length ( const svg_reader& reader, int32_t node, const char* name, float whole, float fallback );

	int32_t svg_target ( const svg_reader& reader, const char* link );

	int32_t svg_linked ( const svg_reader& reader, int32_t node );

	void svg_look_read ( svg_reader& reader, int32_t node, svg_look& look );

	bool svg_view ( const svg_reader& reader, int32_t node, float width, float height, fonts::placement& out );

	void svg_walk ( svg_reader& reader, int32_t node, const fonts::placement& where, const svg_look& look, int32_t depth );

	void svg_children ( svg_reader& reader, int32_t node, const fonts::placement& where, const svg_look& look, int32_t depth );

	bool svg_shape ( const svg_reader& reader, int32_t node, path& out );

	void svg_draw ( svg_reader& reader, const path& line, const fonts::placement& where, const svg_look& look, float opacity );

	int32_t svg_part ( const svg_reader& reader, int32_t node, const char* name, const char* kind );

	void svg_paint ( svg_reader& reader, const stock::text& words, const svg_look& look, const path& line, const fonts::placement& where, paint& out );

	bool svg_gradient ( svg_reader& reader, int32_t node, const path& line, const fonts::placement& where, paint& out );

	const char* svg_inherited ( const svg_reader& reader, int32_t node, const char* name );

	void svg_stops ( svg_reader& reader, int32_t node, stock::list < paint_stop >& out );

	int32_t svg_cut ( svg_reader& reader, const stock::text& link, const path* line, const fonts::placement& where );

	void svg_cut_shapes ( svg_reader& reader, int32_t node, const fonts::placement& where, bool odd, cutout& into, int32_t depth );

}