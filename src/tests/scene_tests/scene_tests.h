#pragma once

#include "tests/suite/suite.h"
#include "tests/world_tests/world_tests.h"
#include "world/lines/lines.h"

namespace tests {

	struct scene_test_types {

		world_test_types base;
		int32_t label = TYPES_NONE;
		int32_t aim = TYPES_NONE;

	};

	struct scene_test_limits {

		world::field_kind kind = world::field_kind::INT8;
		const char* numbers [ 4 ] = { };

	};

	scene_test_types scene_test_register ( world::world& into );

	void scene_test_fill ( world::world& game, const scene_test_types& types );

	stock::text scene_text ( const world::world& game );

	int32_t scene_lines_differing ( const char* a, const char* b );

	void scene_lines_round_trip_a_world ( check& report );

	void scene_lines_change_one_line_per_fact ( check& report );

	void scene_lines_refuse_bad_scenes ( check& report );

	void scene_lines_hold_whole_numbers_to_their_fields ( check& report );

	void scene_tests ( suite& into );

}