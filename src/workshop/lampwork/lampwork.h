#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define LAMPWORK_ENDING ".shade"
#define LAMPWORK_USUAL "shaders/light"

namespace workshop {

	extern const char* const lampwork_starter;

	struct lamp_check {

		stock::text root;
		stock::text path;
		stock::list < stock::text > files;
		uint64_t stamp = 0;
		stock::text problem;

	};

	void lampwork_register ( action_registry& registry );

	bool lampwork_code ( action_context& at, const action_values& given, action_result& out );

	uint64_t lampwork_stamp ( const stock::list < stock::text >& files );

	const stock::text& lampwork_problem ( lamp_check& kept, const stock::text& root, const char* path );

}