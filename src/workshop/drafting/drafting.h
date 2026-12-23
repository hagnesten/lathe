#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct draft_kind {

		const char* noun = nullptr;
		const char* maker = nullptr;
		const char* component = nullptr;
		const char* field = nullptr;
		int64_t size_most = 0;

	};

	bool drafting_load ( const draft_kind& kind, const char* path, stock::text& out, stock::text& why );

	bool drafting_store ( action_context& at, const stock::text& path, const stock::text& before, const stock::text& after, const char* title, action_result& out );

	bool drafting_free ( const draft_kind& kind, const char* path, action_result& out );

	bool drafting_give ( action_context& at, const draft_kind& kind, const char* path, uint64_t id, bool had, action_result& out );

}