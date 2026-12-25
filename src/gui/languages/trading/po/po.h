#pragma once

#include "gui/languages/strings/strings.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define PO_FORMS_MOST 8

namespace gui {

	struct trade_unit {

		language_string said;
		stock::text source;

	};

	struct trade_file {

		stock::text code;
		stock::list < trade_unit > units;

	};

	enum class po_field : uint8_t {

		NOTHING,
		CONTEXT,
		SOURCE,
		SOURCES,
		SAID

	};

	struct po_entry {

		stock::writer context;
		stock::writer source;
		stock::writer said [ PO_FORMS_MOST ];
		bool sourced = false;
		bool counted = false;
		bool unsure = false;
		po_field field = po_field::NOTHING;
		int32_t form = 0;

	};

	struct po_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t line = 0;
		int32_t rule = PLURALS_ONE_OTHER;
		stock::text formula;
		po_entry entry;
		trade_file* into = nullptr;

	};

	void po_write ( const language_table& from, const language_table& to, stock::writer& out );

	void po_words ( stock::writer& out, const char* field, const stock::text& words );

	bool po_read ( const char* letters, int32_t size, trade_file& out, stock::text& why );

	bool po_line ( po_reader& reader, const stock::text& line, stock::text& problem );

	bool po_quoted ( const stock::text& line, int32_t from, stock::writer& out, stock::text& problem );

	void po_keep ( po_reader& reader );

	void po_header ( po_reader& reader, const stock::text& words );

	stock::text po_header_value ( const stock::text& words, const char* name );

}