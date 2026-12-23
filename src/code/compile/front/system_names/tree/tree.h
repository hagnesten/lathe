#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/lookup/lookup.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

namespace code {

	struct name_part {

		stock::text letters;
		int32_t node = -1;
		bool prefix = false;

	};

	struct name_node {

		stock::list < name_part > parts;
		stock::text whole;
		stock::text object;
		stock::text tail;
		int32_t holder = -1;
		bool kept = false;
		bool nested = false;
		bool standard = false;

	};

	struct name_tree {

		stock::list < name_node > nodes;
		stock::list < stock::text > seen;
		stock::lookup types;
		stock::lookup scopes;
		stock::list < int32_t > tags;
		int32_t bare_function = -1;
		int32_t bare_variable = -1;
		bool expanding = false;

	};

	int32_t name_add ( name_tree& tree, bool kept );

	void name_letters ( name_tree& tree, int32_t node, const char* letters );

	void name_letters ( name_tree& tree, int32_t node, const stock::writer& letters );

	void name_source ( name_tree& tree, int32_t node, const char* letters );

	void name_child ( name_tree& tree, int32_t node, int32_t child );

	void name_prefix ( name_tree& tree, int32_t node, int32_t prefix );

	void name_template ( name_tree& tree, int32_t node, int32_t named );

	const stock::text& name_whole ( name_tree& tree, int32_t node );

	int32_t name_holder ( const name_tree& tree, int32_t node );

	bool name_shortened ( name_tree& tree, int32_t node, stock::writer& out );

	void name_write ( name_tree& tree, int32_t node, bool alone, stock::writer& out );

}