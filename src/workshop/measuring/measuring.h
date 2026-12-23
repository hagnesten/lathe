#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "workshop/actions/actions.h"

#define MEASURING_FAR 1.0e6

namespace workshop {

	struct view_grid {

		double at [ 3 ] = { 0.0, 0.0, 0.0 };
		stock::quaternion turn;

	};

	struct measure_state {

		bool held = false;
		bool over = false;
		bool cornered = false;
		int32_t points = 0;
		double at [ 3 ] = { 0.0, 0.0, 0.0 };
		double from [ 3 ] = { 0.0, 0.0, 0.0 };
		double to [ 3 ] = { 0.0, 0.0, 0.0 };

	};

	void measuring_register ( action_registry& registry );

	double measuring_length ( const double* from, const double* to );

	stock::text measuring_words ( const double* from, const double* to );

	void measuring_press ( measure_state& state );

	bool measuring_numbers ( const char* letters, double* out );

	bool measuring_tool ( action_context& at, const action_values& given, action_result& out );

	bool measuring_between ( action_context& at, const action_values& given, action_result& out );

	bool measuring_grid ( action_context& at, const action_values& given, action_result& out );

	bool measuring_grid_selected ( action_context& at, const action_values& given, action_result& out );

	bool measuring_grid_reset ( action_context& at, const action_values& given, action_result& out );

}