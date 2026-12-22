#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/bodies/bodies.h"
#include "animation/skeletal/fits/fits.h"

namespace workshop {

	struct fit_number {

		const char* name = nullptr;
		float* value = nullptr;

	};

	void fits_register ( action_registry& registry );

	bool fits_open ( action_context& at, const action_values& given, body_edit& edit, animation::body_fit& out, action_result& result );

	bool fits_numbers ( const action_values& given, const fit_number* numbers, int32_t count );

	bool fits_store ( action_context& at, body_edit& edit, const animation::body_fit& fit, const char* title, action_result& out );

	bool fits_set ( action_context& at, const action_values& given, action_result& out );

	bool fits_part_set ( action_context& at, const action_values& given, action_result& out );

	bool fits_reset ( action_context& at, const action_values& given, action_result& out );

	bool fits_show ( action_context& at, const action_values& given, action_result& out );

}