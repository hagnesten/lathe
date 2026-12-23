#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"

namespace tests {

	struct spreading_case {

		materials_case scene;
		int32_t wide = 0;

	};

	float spreading_light ( const stock::list < uint8_t >& pixels, int32_t x, int32_t channel );

	float spreading_share ( float pixels, float deviation );

	bool spreading_begin ( check& report, spreading_case& one, const char* words );

	bool spreading_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	bool spreading_draw ( check& report, gpu::device on, spreading_case& one, stock::list < uint8_t >& pixels );

	void spreading_softens_an_edge_of_light ( check& report );

	void spreading_stays_on_its_own_body ( check& report );

	void spreading_costs_nothing_unused ( check& report );

	void spreading_matches_on_the_graphics_card ( check& report );

	void spreading_tests ( suite& into );

}