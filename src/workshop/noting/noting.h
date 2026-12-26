#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"

#define NOTING_WORDS "scene_note.words"
#define NOTING_COLOR "scene_note.color"
#define NOTING_FIRST "Note"

namespace workshop {

	struct scene_remark {

		world::entity one;
		uint64_t id = 0;
		stock::text words;
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	void noting_register ( action_registry& registry );

	void noting_gather ( const world::world& in, stock::list < scene_remark >& out );

	stock::text noting_line ( const stock::text& words );

	bool noting_write ( action_context& at, const action_values& given, action_result& out );

	bool noting_list ( action_context& at, const action_values& given, action_result& out );

	bool noting_go ( action_context& at, const action_values& given, action_result& out );

	bool noting_show ( action_context& at, const action_values& given, action_result& out );

}