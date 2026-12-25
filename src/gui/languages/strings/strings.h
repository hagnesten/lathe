#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/lines/lines.h"
#include "gui/languages/plurals/plurals.h"
#include "sdk/lathe/lathe.h"

#define STRINGS_VERSION 1
#define STRINGS_MISSING_MOST 256
#define STRINGS_NONE -1

namespace gui {

	struct language_string {

		stock::text key;
		stock::text forms [ PLURALS_FORMS ];
		bool counted = false;

	};

	struct language_table {

		stock::text code;
		stock::text name;
		int32_t rule = PLURALS_ONE_OTHER;
		stock::list < language_string > strings;

	};

	struct language_set {

		stock::list < language_table > tables;
		int32_t current = STRINGS_NONE;
		int32_t fallback = STRINGS_NONE;
		stock::list < stock::text > missing;

	};

	bool strings_read ( const char* letters, int32_t size, language_table& out, stock::text& why );

	bool strings_line ( const stock::lines_document& document, int32_t line, language_table& out, stock::text& problem );

	void strings_sort ( language_table& table );

	int32_t strings_find ( const language_table& table, const char* key );

	int32_t strings_table ( const language_set& set, const char* code );

	bool strings_pick ( language_set& set, const char* code );

	const language_string* strings_lookup ( language_set& set, const char* key, const language_table*& from );

	void strings_note_missing ( language_set& set, const char* key );

	void strings_say ( language_set& set, const char* key, const lathe::ui_argument* given, int32_t count, bool counted, int64_t amount, stock::writer& out );

	void strings_fill ( const stock::text& pattern, const char* code, const lathe::ui_argument* given, int32_t count, stock::writer& out );

}