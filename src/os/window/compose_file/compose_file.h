#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/compose/compose.h"

#define COMPOSE_FILE_DEPTH 5
#define COMPOSE_FILE_MOST 16777216
#define COMPOSE_FILE_KEYS 64
#define COMPOSE_FILE_SYSTEM "/usr/share/X11/locale"
#define COMPOSE_FILE_LOCALE "en_US.UTF-8"

namespace os {

	struct compose_node {

		uint32_t keysym = 0;
		int32_t first = -1;
		int32_t next = -1;
		int32_t text_from = 0;
		int32_t text_size = 0;
		uint32_t result = 0;
		bool leaf = false;

	};

	struct compose_table {

		stock::list < compose_node > nodes;
		stock::list < char > texts;
		int32_t sequences = 0;
		int32_t refused = 0;
		int32_t files = 0;

	};

	struct compose_where {

		stock::text home;
		stock::text system;
		stock::text locale;

	};

	struct compose_files_state {

		compose_table* table = nullptr;
		bool tried = false;

	};

	extern compose_files_state compose_files_now;

	void compose_table_clear ( compose_table& into );

	bool compose_file_read ( compose_table& into, const stock::text& path, const compose_where& where, int32_t depth );

	void compose_text_read ( compose_table& into, const char* letters, int32_t size, const compose_where& where, int32_t depth );

	bool compose_line ( compose_table& into, const char* line, int32_t size, const compose_where& where, int32_t depth );

	bool compose_include ( compose_table& into, const char* line, int32_t size, const compose_where& where, int32_t depth );

	bool compose_expand ( const stock::list < char >& written, const compose_where& where, stock::text& out );

	int32_t compose_quoted ( const char* line, int32_t size, int32_t at, stock::list < char >& out );

	bool compose_add ( compose_table& into, const uint32_t* keys, int32_t count, const char* letters, int32_t size, uint32_t result );

	int32_t compose_child ( const compose_table& table, int32_t node, uint32_t keysym );

	bool compose_word ( char letter );

	compose_where compose_where_now ( );

	stock::text compose_locale_name ( );

	stock::text compose_locale_file ( const stock::text& system, const stock::text& locale );

	bool compose_listing ( const stock::text& path, const stock::text& name, bool by_right, stock::text& out );

	bool compose_files_load ( compose_table& into );

	const compose_table* compose_files ( );

	void compose_files_forget ( );

	int32_t compose_type ( const compose_table* table, compose_state& state, uint32_t keysym, stock::list < uint32_t >& out );

	void compose_spill ( compose_state& state, uint32_t keysym );

}