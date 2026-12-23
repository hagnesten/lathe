#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "world/entities/entities.h"

namespace world {

	struct world;

	struct leftover {

		stock::text type;
		stock::text field;
		stock::text values;

	};

	struct older_part {

		stock::text name;
		int32_t count = 0;

	};

	struct older_shape {

		int32_t version = 1;
		stock::list < older_part > parts;

	};

	struct leftover_set {

		entity holder;
		stock::list < leftover > lines;

	};

	struct leftover_store {

		stock::table < uint64_t, leftover_set > sets;
		stock::table < stock::text, older_shape > shapes;

	};

	uint64_t leftovers_key ( entity one );

	void leftovers_put ( world& into, entity one, const leftover& given );

	int32_t leftovers_count ( const world& in );

	int32_t leftovers_drop ( world& from, entity one, const char* type );

	void leftovers_write ( const world& in, entity one, const char* type, stock::lines_writer& out );

	stock::text leftovers_values ( const stock::lines_document& document, int32_t line, int32_t from );

	bool leftovers_known ( const world& in, const leftover& given );

	void leftovers_shapes ( const world& in, stock::lines_writer& out );

	bool leftovers_shape ( const stock::lines_document& document, int32_t line, stock::text& type, older_shape& out );

	bool leftovers_first ( const leftover_set& set, int32_t line );

	bool leftovers_worn ( const world& in, entity one, const leftover& given );

	void leftovers_settle ( world& in );

	void leftovers_gather ( const world& in, stock::lines_writer& out );

	void leftovers_take ( world& into, const char* letters, int32_t size );

	leftover leftovers_line ( const stock::lines_document& document, int32_t line );

}