#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "workshop/masonry/masonry.h"

#define BLOCKING_MOST 256
#define BLOCKING_PIECES_MOST 1024
#define BLOCKING_SEED 0x626c6f636b73ull

namespace workshop {

	void blocking_register ( action_registry& registry );

	world::entity blocking_holder ( const world::world& in, world::entity one );

	void blocking_blocks ( const world::world& in, world::entity holder, stock::list < world::entity >& out );

	uint32_t blocking_stamp ( const world::world& in, world::entity holder );

	void blocking_step ( document& doc );

	void blocking_build ( lathe::desk& at, const void* const* parts );

	uint64_t blocking_block ( document& doc, uint64_t holder, const char* shape, bool cut );

	bool blocking_make ( action_context& at, const action_values& given, action_result& out );

	bool blocking_add ( action_context& at, const action_values& given, action_result& out );

	bool blocking_cut ( action_context& at, const action_values& given, action_result& out );

}