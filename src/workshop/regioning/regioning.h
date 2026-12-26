#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/math/positions/positions.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define REGIONING_LEAST 1.0
#define REGIONING_MOST 4096

namespace workshop {

	struct region_part {

		stock::text path;
		stock::text letters;
		stock::list < world::entity > roots;
		stock::vector3d middle;
		stock::vector3 size;
		bool flat = false;
		int64_t across = 0;
		int64_t along = 0;

	};

	struct region_link {

		world::entity from;
		world::entity to;

	};

	void regioning_register ( action_registry& registry );

	world::entity regioning_root ( const world::world& in, world::entity one );

	void regioning_links ( const document& doc, const stock::table < uint64_t, int32_t >& owners, stock::list < region_link >& out );

	bool regioning_path ( action_context& at, const stock::text& wanted, stock::text& out, stock::text& why );

	bool regioning_box ( const world::world& in, const stock::list < world::entity >& roots, stock::vector3d& middle, stock::vector3& size );

	bool regioning_pack ( action_context& at, region_part& part, stock::text& why );

	bool regioning_leave ( action_context& at, const region_part& part, stock::text& why );

	bool regioning_store ( action_context& at, stock::list < region_part >& parts, stock::text& why );

	bool regioning_roots ( action_context& at, const action_values& given, stock::list < world::entity >& out, stock::text& why );

	bool regioning_ready ( const action_context& at, stock::text& why );

	bool regioning_make ( action_context& at, const action_values& given, action_result& out );

	bool regioning_cut ( action_context& at, const action_values& given, action_result& out );

	bool regioning_edit ( action_context& at, const action_values& given, action_result& out );

	bool regioning_list ( action_context& at, const action_values& given, action_result& out );

}