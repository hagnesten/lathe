#pragma once

#include "tests/suite/suite.h"
#include "sim/grains/falling/falling.h"

#define GRAINS_TESTS_RATE 60.0f
#define GRAINS_TESTS_FINE 16.0f
#define GRAINS_TESTS_GRAVITY 9.81f

namespace tests {

	struct grains_bench {

		sim::grain_kit kit;
		sim::falling_rules rules;
		stock::list < uint8_t > bytes;
		sim::falling_field field;

	};

	bool grains_start ( grains_bench& bench, int32_t width, int32_t height );

	uint32_t grains_kind ( const grains_bench& bench, const char* name );

	void grains_fill ( grains_bench& bench, int32_t x, int32_t y, int32_t width, int32_t height, const char* name );

	int32_t grains_run ( grains_bench& bench, int32_t steps, jobs::pool* on );

	int32_t grains_count ( const grains_bench& bench, const char* name );

	int32_t grains_top ( const grains_bench& bench, int32_t x, const char* name );

	void grains_mixture ( grains_bench& bench );

	void grains_kits_read ( check& report );

	void grains_pile_and_level ( check& report );

	void grains_sort_by_weight ( check& report );

	void grains_meet_as_the_kit_says ( check& report );

	void grains_same_for_any_worker_count ( check& report );

	void grains_two_million_within_budget ( check& report );

	void grains_tests ( suite& into );

}