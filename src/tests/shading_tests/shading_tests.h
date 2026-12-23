#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/math/vectors/vectors.h"

#define SHADING_TEST_CASES 4

namespace tests {

	struct shading_case {

		const char* named = nullptr;
		stock::vector3 light = { 0.0f, 0.0f, 1.0f };
		uint32_t layers = MESH_LAYERS_ALL;
		int32_t wanted = 0;

	};

	extern const shading_case shading_cases [ SHADING_TEST_CASES ];

	bool shading_begin ( check& report, materials_case& one );

	void shading_sun ( const shading_case& of, materials_case& one );

	void shading_say ( check& report, gpu::device on, materials_case& one, const char* named, int32_t wanted );

	void shading_answers_each_light ( check& report );

	void shading_says_what_is_missing ( check& report );

	void shading_matches_on_the_graphics_card ( check& report );

	void shading_tests ( suite& into );

}