#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define SHEETS_DEEPEST 64
#define SHEETS_SIZE_MOST 536870912
#define SHEETS_NONE -1

namespace content {

	enum class sheet_kind : uint8_t {

		TEXT,
		MAP,
		LIST

	};

	struct sheet_node {

		int32_t key = 0;
		int32_t key_size = 0;
		int32_t text = 0;
		int32_t text_size = 0;
		int32_t first = SHEETS_NONE;
		int32_t last = SHEETS_NONE;
		int32_t next = SHEETS_NONE;
		sheet_kind kind = sheet_kind::TEXT;

	};

	struct sheet_page {

		int64_t id = 0;
		int32_t type = 0;
		int32_t root = SHEETS_NONE;
		bool stripped = false;

	};

	struct sheet {

		stock::list < char > letters;
		stock::list < sheet_node > nodes;
		stock::list < sheet_page > pages;

	};

	struct sheets_reader {

		const char* from = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t column = 0;
		int32_t depth = 0;
		const char* wrong = nullptr;
		sheet& out;

	};

	bool sheets_read ( const char* letters, int32_t size, sheet& out, stock::text& why );

	bool sheets_page ( sheets_reader& reader );

	void sheets_next ( sheets_reader& reader );

	bool sheets_fail ( sheets_reader& reader, const char* wrong );

	char sheets_letter ( const sheets_reader& reader, int32_t at );

	bool sheets_ends ( const sheets_reader& reader, int32_t at );

	bool sheets_dash ( const sheets_reader& reader );

	bool sheets_block ( sheets_reader& reader, int32_t into );

	bool sheets_entry ( sheets_reader& reader, int32_t into, int32_t column );

	bool sheets_value ( sheets_reader& reader, int32_t into, int32_t column, bool keyed );

	bool sheets_flow ( sheets_reader& reader, int32_t into );

	bool sheets_flow_gap ( sheets_reader& reader );

	bool sheets_quoted ( sheets_reader& reader, int32_t& from, int32_t& size );

	bool sheets_escape ( sheets_reader& reader );

	void sheets_plain ( sheets_reader& reader, int32_t column, int32_t& from, int32_t& size );

	void sheets_standing ( sheets_reader& reader, int32_t column, int32_t& from, int32_t& size );

	int32_t sheets_colon ( const sheets_reader& reader );

	void sheets_fold ( sheets_reader& reader, int32_t start );

	int32_t sheets_add ( sheet& out, int32_t into );

	int32_t sheets_child ( const sheet& in, int32_t node, const char* key );

	int32_t sheets_under ( const sheet& in, int32_t node, const char* first, const char* second );

	int32_t sheets_count ( const sheet& in, int32_t node );

	stock::text sheets_text ( const sheet& in, int32_t node );

	stock::text sheets_key ( const sheet& in, int32_t node );

	bool sheets_named ( const sheet& in, int32_t node, const char* key );

	double sheets_real ( const sheet& in, int32_t node, double otherwise );

	int64_t sheets_whole ( const sheet& in, int32_t node, int64_t otherwise );

}