#pragma once

#include "stock/containers/list/list.h"
#include "stock/formats/lines/lines.h"
#include "stock/strings/text/text.h"
#include "world/types/types.h"

#define TAGS_SPACE "tags::"
#define TAGS_WORD "tag"
#define TAGS_NAME_MOST 48
#define TAGS_MOST 1024

namespace world {

	bool tags_named ( const stock::text& name );

	bool tags_own ( const stock::text& type );

	stock::text tags_type ( const stock::text& name );

	int32_t tags_find ( const type_registry& registry, const stock::text& name );

	int32_t tags_add ( type_registry& registry, const stock::text& name, stock::text& why );

	int32_t tags_learn ( type_registry& registry, const stock::text& type );

	void tags_list ( const type_registry& registry, stock::list < int32_t >& out );

	void tags_add_all ( type_registry& registry, const stock::list < stock::text >& names );

	void tags_write ( const stock::list < stock::text >& names, stock::lines_writer& out );

	bool tags_read ( const stock::lines_document& document, int32_t line, stock::list < stock::text >& names, stock::text& why );

	bool tags_join ( stock::list < stock::text >& names, const stock::text& name, stock::text& why );

}