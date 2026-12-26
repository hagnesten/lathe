#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "gui/languages/strings/strings.h"

#define PHRASES_VERSION 1
#define PHRASES_LACKING_MOST 4096
#define PHRASES_COUNTED 16
#define PHRASES_DIGITS_MOST 18
#define PHRASES_NUMBER '#'

namespace gui {

	struct phrase_book {

		language_table table;
		stock::list < stock::text > lacking;
		stock::text counted [ PHRASES_COUNTED ];
		int32_t counted_next = 0;
		bool gathering = false;

	};

	bool phrases_read ( const char* letters, int32_t size, language_table& out, stock::text& why );

	bool phrases_line ( const stock::lines_document& document, int32_t line, language_table& out, stock::text& problem );

	bool phrases_forms ( const stock::lines_document& document, int32_t line, language_string& out );

	bool phrases_wordless ( const char* words );

	int32_t phrases_number ( const char* words, int64_t& amount, bool& whole );

	const char* phrases_count ( phrase_book& book, const char* words, int32_t digits, int64_t amount, bool whole );

	const char* phrases_say ( phrase_book* book, const char* words );

	stock::text phrases_text ( const phrase_book& book );

}