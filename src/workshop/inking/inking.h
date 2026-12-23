#pragma once

#include "workshop/actions/actions.h"
#include "workshop/coloring/coloring.h"

namespace workshop {

	void inking_register ( action_registry& registry );

	const char* inking_scheme ( int32_t scheme );

	const char* inking_scheme_title ( int32_t scheme );

	int32_t inking_scheme_find ( const char* name );

	bool inking_use ( action_context& at, const action_values& given, action_result& out );

	const char* inking_name ( int32_t tone );

	const char* inking_title ( int32_t tone );

	int32_t inking_find ( const char* name );

	float inking_size ( float wanted );

	bool inking_resize ( action_context& at, const action_values& given, action_result& out );

	bool inking_color ( action_context& at, const action_values& given, action_result& out );

	bool inking_reset ( action_context& at, const action_values& given, action_result& out );

}