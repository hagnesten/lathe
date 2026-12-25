#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "stock/formats/lines/lines.h"
#include "code/reflect/declarations/declarations.h"
#include "world/layouts/listing/listing.h"

#define REFERENCE_WORDS "words.lines"

namespace code {

	struct reference_entry {

		stock::text name;
		stock::text shape;
		stock::text fallback;
		stock::text range;
		stock::text words;

	};

	struct reference_group {

		declared_kind kind = declared_kind::STRUCT;
		stock::text name;
		stock::text words;
		stock::list < reference_entry > entries;
		stock::list < reference_entry > methods;

	};

	struct reference_file {

		stock::text name;
		stock::list < reference_group > groups;

	};

	struct reference_page {

		stock::list < reference_file > files;
		stock::list < stock::text > missing;
		stock::list < stock::text > unknown;
		int32_t named = 0;

	};

	struct reference_reader {

		stock::lines_document words;
		stock::list < bool > used;
		reference_page* into = nullptr;

	};

	bool reference_gather ( const stock::text& sdk, reference_page& out, stock::text& why );

	bool reference_header ( reference_reader& reader, const stock::text& path, const stock::text& name, stock::text& why );

	bool reference_find ( reference_reader& reader, const stock::text& key, stock::text& words, bool& inner );

	bool reference_describe ( reference_reader& reader, const stock::text& key, const char* tip, stock::text& words );

	void reference_struct ( reference_reader& reader, const declared_unit& unit, const declaration& one, reference_group& group );

	void reference_methods ( reference_reader& reader, const declared_unit& unit, const declaration& one, reference_group& group );

	const world::type_row* reference_row ( const stock::text& name );

	const world::field_row* reference_field ( const world::type_row* row, const stock::text& name );

	bool reference_spare ( const stock::text& name );

	stock::text reference_type ( const declared_unit& unit, int32_t index );

	stock::text reference_call ( const declared_unit& unit, const declaration& one );

	void reference_write ( const reference_page& page, stock::writer& out );

	void reference_table ( const stock::list < reference_entry >& entries, const char* first, bool valued, stock::writer& out );

	void reference_cell ( const stock::text& words, stock::writer& out );

}