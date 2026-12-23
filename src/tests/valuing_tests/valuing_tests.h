#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	struct valuing_case {

		materials_case one;
		float moving = 0.0f;
		int32_t looks = 0;

	};

	bool valuing_begin ( check& report, materials_case& one );

	void valuing_give ( world::world& in, world::entity one, const char* first, const lathe::vector4& a, const char* second, const lathe::vector4& b );

	void valuing_changes_one_entity_alone ( check& report );

	bool valuing_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void valuing_keeps_few_looks ( check& report );

	void valuing_says_what_is_wrong ( check& report );

	void valuing_matches_on_the_graphics_card ( check& report );

	void valuing_tests ( suite& into );

}