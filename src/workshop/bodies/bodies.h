#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/shelf/shelf.h"

namespace workshop {

	struct body_edit {

		const animation::shelf_model* model = nullptr;
		animation::anatomy body;
		stock::text path;
		stock::text before;

	};

	void bodies_register ( action_registry& registry );

	bool bodies_write ( const stock::text& path, const stock::text& text, stock::text& why );

	bool bodies_open ( action_context& at, const action_values& given, body_edit& out, action_result& result );

	bool bodies_store ( action_context& at, const body_edit& edit, const char* title, action_result& out );

	int32_t bodies_part ( const char* name, action_result& out );

	bool bodies_part_set ( action_context& at, const action_values& given, action_result& out );

	bool bodies_borrow ( action_context& at, const action_values& given, action_result& out );

	bool bodies_borrow_stop ( action_context& at, const action_values& given, action_result& out );

	bool bodies_read ( action_context& at, const action_values& given, action_result& out );

	bool bodies_show ( action_context& at, const action_values& given, action_result& out );

}