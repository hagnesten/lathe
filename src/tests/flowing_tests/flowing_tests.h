#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "tests/suite/suite.h"
#include "physics/liquid/flowing/flowing.h"
#include "physics/liquid/skinning/skinning.h"

#define FLOWING_STEP ( 1.0f / 60.0f )
#define FLOWING_POOL_HASH 0x0751B6BB448DD5A3ull

namespace tests {

	struct flowing_bench {

		physics::space space;
		physics::flow_rule rule;
		physics::soft_state state;
		stock::list < physics::zone > zones;
		jobs::pool* workers = nullptr;

	};

	void flowing_fill ( flowing_bench& bench, stock::vector3 from, stock::vector3 to );

	int32_t flowing_box ( flowing_bench& bench, stock::vector3 at, stock::vector3 half, float mass );

	void flowing_tank ( flowing_bench& bench, float half );

	void flowing_run ( flowing_bench& bench, int32_t ticks );

	stock::vector3 flowing_middle ( const flowing_bench& bench );

	float flowing_spread ( const flowing_bench& bench );

	void flowing_lies_level ( check& report );

	void flowing_floats_what_is_lighter ( check& report );

	void flowing_falls_and_keeps_its_push ( check& report );

	void flowing_runs_slower_when_thick ( check& report );

	void flowing_clings_into_a_ball ( check& report );

	void flowing_goes_the_same_on_every_core ( check& report );

	void flowing_shows_a_closed_surface ( check& report );

	void flowing_tests ( suite& into );

}