#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"
#include "workshop/naming/naming.h"

#define HIERARCHY_MARK_SIDE 20.0f
#define HIERARCHY_EDGE 0.25f
#define HIERARCHY_LINE 2.0f
#define HIERARCHY_COLUMN 84.0f
#define HIERARCHY_NAME_LEAST 150.0f

namespace workshop {

	struct hierarchy_place {

		world::entity one;
		uint64_t key = 0;
		int32_t order = 0;

	};

	struct hierarchy_mark {

		int32_t world::type_registry::* type = nullptr;
		gui::glyph shape = gui::glyph::ENTITY;

	};

	void views_hierarchy ( shell& made );

	void views_hierarchy_columns ( shell& made );

	int32_t views_hierarchy_room ( const shell& made, float width );

	int32_t views_hierarchy_heading ( shell& made, int32_t shows );

	void views_hierarchy_cells ( shell& made, world::entity one );

	void views_hierarchy_sort ( const document& doc, const world::world& in, stock::list < world::entity >& shown );

	gui::glyph views_hierarchy_glyph ( const world::world& in, world::entity one );

	void views_hierarchy_drag ( shell& made );

	int32_t views_hierarchy_edge ( const shell& made, const row_place& place, float y );

	void views_hierarchy_rename ( shell& made, uint64_t id, const stock::text& name, int32_t depth );

	void views_hierarchy_pick ( shell& made, world::entity one, const stock::text& name, int32_t row, int32_t depth, int32_t fold );

	void views_hierarchy_row ( shell& made, world::entity one, int32_t depth, bool tree );

	void views_hierarchy_marks ( shell& made, int32_t row, uint64_t id );

	void views_hierarchy_mark ( shell& made, const char* key, bool shown, const char* words, const char* name, const action_line& command, gui::glyph shape, bool on );

}