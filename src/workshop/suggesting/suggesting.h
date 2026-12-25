#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/writing/writing.h"
#include "workshop/coloring/coloring.h"
#include "code/reflect/declarations/declarations.h"
#include "code/reflect/source/source.h"

#define SUGGESTING_SHOWN 12
#define SUGGESTING_WORD_LEAST 3
#define SUGGESTING_WORDS_MOST 2000
#define SUGGESTING_FILES_MOST 256
#define SUGGESTING_BACK_LINES 400

namespace workshop {

	enum class suggestion_kind : uint8_t {

		KEYWORD,
		TYPE,
		FIELD,
		FUNCTION,
		VALUE,
		SPACE,
		WORD

	};

	struct suggestion {

		stock::text name;
		stock::text detail;
		stock::text owner;
		suggestion_kind kind = suggestion_kind::WORD;

	};

	struct suggestion_index {

		stock::list < suggestion > items;
		stock::list < stock::text > types;
		code_names names;
		stock::list < code::source_define > switches;
		stock::text module;
		stock::text header;

	};

	struct suggestion_ask {

		stock::text prefix;
		stock::text owner;
		bool members = false;
		text_spot from;

	};

	void suggesting_build ( suggestion_index& into, const stock::text& header, const stock::text& module );

	void suggesting_switches ( suggestion_index& into );

	void suggesting_keywords ( suggestion_index& into );

	void suggesting_file ( suggestion_index& into, const stock::text& path );

	stock::text suggesting_type_name ( const code::declared_unit& unit, int32_t index );

	void suggesting_add ( suggestion_index& into, const stock::text& name, const stock::text& detail, const stock::text& owner, suggestion_kind kind );

	bool suggesting_context ( const text_document& doc, suggestion_ask& out );

	stock::text suggesting_type_of ( const text_document& doc, const suggestion_index& index, const stock::text& variable, int32_t before );

	void suggesting_find ( const suggestion_index& index, const text_document& doc, const suggestion_ask& ask, stock::list < suggestion >& out );

	int32_t suggesting_score ( const stock::text& name, const stock::text& prefix );

	bool suggesting_has ( const stock::list < suggestion >& list, const stock::text& name );

}