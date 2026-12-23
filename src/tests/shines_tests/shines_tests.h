#pragma once

#include "tests/suite/suite.h"
#include "tests/lighting_tests/lighting_tests.h"

#define SHINES_TEST_FILE "lamp.shade"

namespace tests {

	struct shines_stage {

		lighting_stage light;

		~shines_stage ( );

	};

	struct shines_change {

		lighting_stage* stage = nullptr;
		const char* words = nullptr;
		int32_t frame = 0;
		int32_t heard = 0;

	};

	bool shines_start ( check& report, shines_stage& made );

	bool shines_write ( const lighting_stage& stage, const char* words );

	bool shines_change_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool shines_draw_change ( check& report, shines_change& change, stock::list < uint8_t >& pixels );

	void shines_plain_code_looks_as_without ( check& report );

	void shines_code_says_how_light_falls_off ( check& report );

	void shines_code_says_how_shadows_look ( check& report );

	void shines_code_knows_the_place ( check& report );

	void shines_place_comes_from_the_world ( check& report );

	void shines_follow_a_changed_file ( check& report );

	void shines_mistakes_are_named ( check& report );

	void shines_graphs_are_refused ( check& report );

	void shines_action_writes_a_file ( check& report );

	void shines_picker_offers_code ( check& report );

	void shines_tests ( suite& into );

}