#pragma once

#include "code/compile/front/expand/expand.h"

namespace code {

	struct imports_state {

		stock::list < expand_macro > macros;
		stock::list < int32_t > macro_of;
		stock::list < expand_level > levels;
		stock::list < source_branch > branches;
		stock::list < expand_context > contexts;
		stock::list < piece > pool;
		stock::list < piece > held;
		stock::list < expand_pack > packing;
		stock::list < expand_pack > hiding;

	};

	void imports_exchange ( expander& into, imports_state& other );

	void imports_enter ( expander& into, int32_t entered );

	void imports_layer ( expand_layers& layers, int32_t token, int32_t value );

	bool imports_take ( expander& into, const piece& word );

	bool imports_words ( const stock::list < piece >& line, int32_t first, stock::writer& name, bool& part );

	void imports_declare ( expander& into, const piece& at, const stock::text& name, bool interface );

	void imports_import ( expander& into, const piece& at, const stock::text& name, bool passed );

	bool imports_find ( expander& into, const stock::text& name, stock::text& found );

	int32_t imports_read ( expander& into, const piece& at, const stock::text& name );

	void imports_seen ( expander& into, int32_t file );

	bool imports_guarded ( expander& into, int32_t file );

	bool imports_drops ( expander& into, const piece& one );

	stock::text imports_primary ( const stock::text& name );

	int32_t imports_module_of ( const expander& from, int32_t token );

	int32_t imports_attached ( const expander& from, int32_t token );

	bool imports_passes ( const expander& from, int32_t giving, int32_t wanted );

	bool imports_reaches ( const expander& from, int32_t asking, int32_t wanted );

	bool imports_sees ( const expander& from, int32_t asking, int32_t token, bool exported );

}