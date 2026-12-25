#pragma once

#include "content/grids/grids.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "world/rosters/rosters.h"
#include "world/types/types.h"
#include "world/world/world.h"

namespace workshop {

	struct single_sheet {

		stock::text path;
		stock::text relative;
		stock::text seen;
		int64_t stamp = -1;
		int64_t size = -1;
		uint64_t layout = 0;
		content::grid file;
		world::roster* made = nullptr;
		stock::text problem;
		stock::text type;
		bool drawing = false;

		single_sheet ( ) = default;

		single_sheet ( const single_sheet& ) = delete;

		single_sheet& operator = ( const single_sheet& ) = delete;

		~single_sheet ( );

	};

	void singles_register ( action_registry& registry );

	int32_t singles_type ( const world::type_registry& types, const stock::text& relative );

	int32_t singles_home ( const world::type_registry& types, const stock::text& folder, stock::text& inside );

	bool singles_look ( single_sheet& sheet, world::world& in, const stock::text& root, const stock::text& path );

	void singles_drop ( single_sheet& sheet );

	bool singles_place ( const action_context& at, const action_values& given, stock::text& path, stock::text& relative, int32_t& type, stock::text& why );

	bool singles_read ( const stock::text& path, content::grid& out, stock::text& why );

	bool singles_store ( action_context& at, const stock::text& path, const content::grid& made, const char* title, stock::text& why );

	bool singles_gives ( const content::grid& of, const stock::text& field );

	void singles_clear ( content::grid& of, const stock::text& field );

	stock::text singles_plain ( const world::type_registry& types, const world::type_record& record, const stock::text& field, const stock::text& given );

	void singles_named ( const world::type_registry& types, const stock::text& named, stock::list < int32_t >& out );

	bool singles_create ( action_context& at, const action_values& given, action_result& out );

	bool singles_set ( action_context& at, const action_values& given, action_result& out );

	bool singles_reset ( action_context& at, const action_values& given, action_result& out );

	bool singles_pick ( action_context& at, const action_values& given, action_result& out );

	bool singles_show ( action_context& at, const action_values& given, action_result& out );

}