#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/math/vectors/vectors.h"

#define LOBES_TEST_CASES 9
#define LOBES_TEST_STEPS 300

namespace tests {

	struct lobes_case {

		const char* named = nullptr;
		const char* words = nullptr;
		stock::vector3 light = { };
		float rough = 1.0f;
		float coat = 0.0f;
		float coat_rough = 0.0f;
		float cloth = 0.0f;
		float cloth_rough = 0.5f;
		float through = 0.0f;
		float soft = 0.0f;
		float wide = 0.0f;

	};

	extern const lobes_case lobes_cases [ LOBES_TEST_CASES ];

	float lobes_gloss ( stock::vector3 light, stock::vector3 half, float wide, float high );

	float lobes_cloth_summed ( float facing, float rough );

	float lobes_worked ( const lobes_case& of );

	void lobes_cloth_shares_match_a_plain_sum ( check& report );

	void lobes_light_a_pane_as_worked_out ( check& report );

	void lobes_fade_light_with_depth ( check& report );

	void lobes_match_on_the_graphics_card ( check& report );

	void lobes_tests ( suite& into );

}