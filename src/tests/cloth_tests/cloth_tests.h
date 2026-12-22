#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "physics/soft/softness/softness.h"
#include "physics/soft/weaving/weaving.h"

#define CLOTH_STEP ( 1.0f / 60.0f )

namespace tests {

	struct cloth_bench {

		physics::space space;
		physics::fabric fabric;
		physics::soft_form form;
		physics::soft_rule rule;
		physics::soft_state state;
		stock::list < physics::zone > zones;
		stock::list < physics::soft_pin > pins;

	};

	void cloth_hang ( cloth_bench& bench, const physics::pose& at, int32_t rows_held );

	void cloth_run ( cloth_bench& bench, int32_t ticks );

	int32_t cloth_ground ( cloth_bench& bench );

	void cloth_weighs_and_rows_stand_apart ( check& report );

	void cloth_stretches_by_its_own_weight ( check& report );

	void cloth_bends_like_a_beam ( check& report );

	void cloth_falls_as_fast_as_the_air_lets_it ( check& report );

	void cloth_lies_over_a_ball ( check& report );

	void cloth_catches_a_falling_ball ( check& report );

	void cloth_keeps_its_layers_apart ( check& report );

	void cloth_sleeps_and_wakes ( check& report );

	void cloth_tests ( suite& into );

}