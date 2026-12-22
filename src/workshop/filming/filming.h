#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "films/making/making.h"
#include "workshop/actions/actions.h"

#define FILMING_WIDE ( 16.0 / 9.0 )

namespace workshop {

	void filming_register ( action_registry& registry );

	bool filming_place ( action_context& at, const action_values& given, action_result& out );

	bool filming_facts ( action_context& at, const action_values& given, action_result& out );

	bool filming_convert ( action_context& at, const action_values& given, action_result& out );

	bool filming_stop ( action_context& at, const action_values& given, action_result& out );

	bool filming_file ( const action_context& at, const char* given, stock::text& out, stock::text& why );

	stock::text filming_said ( const films::making_job& job );

	stock::text filming_progress ( const films::making_job& job );

}