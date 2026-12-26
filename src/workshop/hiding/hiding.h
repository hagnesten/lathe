#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/lines/lines.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/measuring/measuring.h"

#define HIDING_FILE "view.lines"
#define HIDING_LAYERS_MOST 32
#define HIDING_GRID 7

namespace workshop {

	struct hiding_state {

		stock::list < uint64_t > hidden;
		stock::list < uint64_t > locked;
		stock::list < stock::text > pick_only;
		stock::list < stock::text > hidden_layers;
		stock::list < stock::text > locked_layers;
		view_grid grid;
		bool sketches_hidden = false;
		stock::list < stock::text > sketches_off;

	};

	bool hiding_under ( const stock::list < uint64_t >& ids, const world::world& in, world::entity one );

	bool hiding_tagged ( const stock::list < stock::text >& layers, const world::world& in, world::entity one );

	void hiding_names ( stock::lines_writer& out, const char* word, const stock::list < stock::text >& names );

	bool hiding_hidden ( const hiding_state& state, const world::world& in, world::entity one );

	bool hiding_locked ( const hiding_state& state, const world::world& in, world::entity one );

	bool hiding_pickable ( const hiding_state& state, const world::world& in, world::entity one );

	bool hiding_shown ( const void* given, const world::world& in, world::entity one );

	void hiding_read ( const stock::text& folder, hiding_state& out );

	void hiding_grid_read ( const stock::lines_document& document, int32_t line, view_grid& out );

	bool hiding_write ( const stock::text& folder, const hiding_state& state, stock::text& why );

	void hiding_register ( action_registry& registry );

	bool hiding_ids ( action_context& at, const action_values& given, stock::list < uint64_t >& out, action_result& result );

	bool hiding_keep ( action_context& at, action_result& out );

	bool hiding_hide ( action_context& at, const action_values& given, action_result& out );

	bool hiding_lock ( action_context& at, const action_values& given, action_result& out );

	bool hiding_show_all ( action_context& at, const action_values& given, action_result& out );

	bool hiding_filter ( action_context& at, const action_values& given, action_result& out );

}