#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/middle/suspend/suspend.h"

namespace code {

	struct starting_plan {

		suspend_state frame;
		int64_t index = 0;
		int64_t object = -1;
		stock::list < int64_t > parameters;
		int32_t body = -1;
		int32_t total = -1;
		int32_t reach = -1;
		int32_t mask = -1;
		int32_t freed = -1;
		stock::list < operand > given;

	};

	int32_t starting_promise ( translation& t, int32_t place );

	void starting_given ( translation& t, starting_plan& plan, int32_t place );

	bool starting_possible ( translation& t, int32_t place );

	void starting_plan_frame ( translation& t, starting_plan& plan );

	void starting_body_symbol ( translation& t, starting_plan& plan );

	void starting_hold ( translation& t, int32_t raw, int32_t size, bool only_thrown );

	int32_t starting_allocate ( translation& t, starting_plan& plan, int32_t place );

	void starting_failed ( translation& t, int32_t raw, int32_t place );

	void starting_parameters ( translation& t, const starting_plan& plan, int32_t place );

	void starting_build_promise ( translation& t, const starting_plan& plan, int32_t place );

	void starting_return ( translation& t, int32_t depth, int32_t place );

	void starting_enter ( translation& t, starting_plan& plan, int32_t place );

	void starting_swap ( translation& t, const starting_plan& plan );

	void starting_handler ( translation& t, int32_t ended, int32_t place );

	void starting_body ( translation& t, starting_plan& plan, int32_t place );

	void starting_settle ( translation& t, const starting_plan& plan, int32_t body );

	void starting_function ( translation& t );

	void starting_co_return ( translation& t );

}