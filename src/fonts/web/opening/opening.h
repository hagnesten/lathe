#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/view/view.h"
#include "fonts/web/glyphs/glyphs.h"
#include "fonts/writing/builder/builder.h"

#define WEB_NAMES 63
#define WEB_TABLES_MOST 4096
#define WEB_FONTS_MOST 256
#define WEB_BYTES_MOST 268435456

namespace fonts {

	struct web_table {

		uint32_t name = 0;
		int64_t from = 0;
		int64_t size = 0;
		int64_t whole = 0;
		bool changed = false;

	};

	struct web_font {

		stock::list < web_table > tables;
		stock::list < uint8_t > bytes;
		view opened;

	};

	extern const char* const web_names [ WEB_NAMES ];

	bool web_is ( const view& file );

	bool web_open_first ( const view& file, stock::list < uint8_t >& out );

	bool web_tables ( web_stream& from, int32_t count, web_font& made );

	const web_table* web_find ( const web_font& from, const stock::list < int32_t >& chosen, const char* name );

	bool web_build ( const web_font& from, const stock::list < int32_t >& chosen, bool cff, stock::list < uint8_t >& out );

	bool web_open_second ( const view& file, stock::list < uint8_t >& out );

	bool web_open ( const view& file, stock::list < uint8_t >& out );

	bool web_settle ( stock::list < uint8_t >& bytes );

}