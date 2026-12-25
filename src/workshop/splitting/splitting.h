#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/actions/actions.h"

#define SPLITTING_PLACES 10

namespace workshop {

	struct splitting_place {

		const char* name = nullptr;
		const char* view = nullptr;

	};

	extern const splitting_place splitting_places [ SPLITTING_PLACES ];

	void splitting_register ( action_registry& registry );

	bool splitting_run ( action_context& at, const action_values& given, action_result& out );

	bool splitting_part ( action_context& at, const action_values& given, action_result& out );

	bool splitting_camera ( const action_context& at, uint64_t id );

}