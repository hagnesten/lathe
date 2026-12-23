#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/shelf/shelf.h"

namespace workshop {

	struct flesh_edit {

		const animation::shelf_model* model = nullptr;
		stock::text path;
		stock::text before;

	};

	void fleshing_register ( action_registry& registry );

	bool fleshing_open ( action_context& at, const action_values& given, flesh_edit& out, action_result& result );

	int32_t fleshing_count ( const action_values& given, const char* name, int32_t usual, int32_t least, int32_t most );

	stock::text fleshing_counts ( const models::flesh& of );

	stock::text fleshing_kept ( const models::flesh& of );

	stock::text fleshing_said ( const models::flesh& of );

	bool fleshing_make ( action_context& at, const action_values& given, action_result& out );

	bool fleshing_remove ( action_context& at, const action_values& given, action_result& out );

	bool fleshing_read ( action_context& at, const action_values& given, action_result& out );

}