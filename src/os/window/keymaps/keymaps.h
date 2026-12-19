#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define KEYMAPS_PER 6
#define KEYMAPS_CODE_MOST 4095
#define KEYMAPS_LEVELS 4
#define KEYMAPS_END 0
#define KEYMAPS_WORD 1
#define KEYMAPS_NUMBER 2
#define KEYMAPS_TEXT 3
#define KEYMAPS_NAME 4
#define KEYMAPS_MARK 5

namespace os {

	struct keymap_token {

		int32_t kind = KEYMAPS_END;
		int32_t from = 0;
		int32_t size = 0;

	};

	struct keymap_code {

		stock::text name;
		int32_t code = 0;

	};

	struct keymap_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		stock::list < keymap_token > tokens;
		stock::list < keymap_code > codes;

	};

	struct keymap {

		int32_t least = 0;
		int32_t most = -1;
		stock::list < uint32_t > keysyms;

	};

	bool keymap_read ( const char* letters, int64_t size, keymap& out );

	void keymap_tokens ( keymap_reader& reader );

	bool keymap_is ( const keymap_reader& reader, int32_t at, int32_t kind, const char* words );

	bool keymap_mark ( const keymap_reader& reader, int32_t at, char mark );

	int32_t keymap_close ( const keymap_reader& reader, int32_t at );

	int32_t keymap_number ( const keymap_reader& reader, int32_t at );

	int32_t keymap_find ( const keymap_reader& reader, int32_t at );

	void keymap_codes ( keymap_reader& reader, int32_t from, int32_t end );

	void keymap_symbols ( keymap_reader& reader, int32_t from, int32_t end, keymap& out );

	void keymap_key ( keymap_reader& reader, int32_t from, int32_t end, uint32_t* levels );

	void keymap_levels ( const keymap_reader& reader, int32_t from, int32_t end, uint32_t* levels );

	uint32_t keymap_symbol ( const keymap_reader& reader, int32_t at );

	const uint32_t* keymap_row ( const keymap& map, uint32_t code );

	uint32_t keymap_typed ( const keymap& map, uint32_t code, uint32_t state );

	uint32_t keymap_keysym ( const keymap& map, uint32_t code, uint32_t state );

}