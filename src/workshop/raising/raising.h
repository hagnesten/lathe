#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/errands/errands.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define RAISING_DEEPEST 8

namespace workshop {

	void raising_register ( action_registry& registry );

	void raising_attach ( action_context& at, document& doc );

	void raising_step ( void* self, document& doc );

	bool raising_takes ( const code::errand& one, const char* type );

	bool raising_ready ( const world::world& in, world::entity one, const code::errand& by );

	bool raising_any ( const world::world& in, world::entity one );

	uint64_t raising_owner ( const world::world& in, world::entity one );

	int32_t raising_depth ( const document& doc, uint64_t id );

	void raising_products ( const world::world& in, uint64_t owner, stock::list < uint64_t >& out );

	void raising_family ( const world::world& in, uint64_t owner, stock::list < uint64_t >& out );

	bool raising_drop ( document& doc, uint64_t id, uint64_t owner, const stock::list < uint64_t >& family );

	bool raising_clear ( document& doc, uint64_t owner );

	bool raising_run ( action_context& at, document& doc, uint64_t owner, const code::errand& by, stock::text& why );

	bool raising_one ( action_context& at, document& doc, uint64_t owner, stock::text& why );

	void raising_strays ( document& doc );

	bool raising_again ( action_context& at, const action_values& given, action_result& out );

	bool raising_release ( action_context& at, const action_values& given, action_result& out );

}