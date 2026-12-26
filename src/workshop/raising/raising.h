#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/errands/errands.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"

#define RAISING_DEEPEST 8

namespace workshop {

	struct touched_part {

		uint32_t key = 0;
		uint64_t id = 0;
		stock::text names;
		stock::list < stock::text > parts;
		stock::list < stock::text > texts;

	};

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

	void raising_names ( const char* names, stock::list < stock::text >& out );

	void raising_touch ( document& doc );

	void raising_gone ( const world::world& in, world::entity owner, stock::list < uint32_t >& out );

	uint32_t raising_key ( const stock::text& builder, uint32_t number );

	void raising_save ( const document& doc, uint64_t owner, stock::list < touched_part >& out );

	stock::text raising_renamed ( const stock::text& lines, uint64_t from, uint64_t to );

	bool raising_restore ( document& doc, uint64_t id, const touched_part& kept, stock::text& why );

	bool raising_fresh ( action_context& at, const action_values& given, action_result& out );

	bool raising_run ( action_context& at, document& doc, uint64_t owner, const code::errand& by, const stock::list < touched_part >& kept, stock::text& why );

	bool raising_one ( action_context& at, document& doc, uint64_t owner, stock::text& why );

	void raising_strays ( document& doc );

	bool raising_again ( action_context& at, const action_values& given, action_result& out );

	bool raising_release ( action_context& at, const action_values& given, action_result& out );

}