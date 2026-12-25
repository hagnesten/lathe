#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "gui/languages/strings/strings.h"

#define PHRASES_VERSION 1
#define PHRASES_LACKING_MOST 4096

namespace gui {

	struct phrase_book {

		language_table table;
		stock::list < stock::text > lacking;
		bool gathering = false;

	};

	bool phrases_read ( const char* letters, int32_t size, language_table& out, stock::text& why );

	bool phrases_line ( const stock::lines_document& document, int32_t line, language_table& out, stock::text& problem );

	bool phrases_wordless ( const char* words );

	const char* phrases_say ( phrase_book* book, const char* words );

	stock::text phrases_text ( const phrase_book& book );

}