#pragma once

#include "gui/style/style.h"
#include "workshop/actions/actions.h"

#define LIVERY_TONES 14

namespace workshop {

	void livery_register ( action_registry& registry );

	gui::tone livery_tone ( int32_t at );

	const char* livery_name ( int32_t at );

	const char* livery_title ( int32_t at );

	int32_t livery_find ( const char* name );

	bool livery_color ( action_context& at, const action_values& given, action_result& out );

	bool livery_reset ( action_context& at, const action_values& given, action_result& out );

}