#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "graphics/shelves/shelves.h"

#define SHELVES_TEST_FRAMES 4
#define SHELVES_TEST_ACROSS 5

namespace tests {

	struct shelves_case {

		materials_case one;
		float item_step = 0.0f;
		float eye_step = 0.0f;
		int32_t draws [ SHELVES_TEST_FRAMES + 1 ] = { };

	};

	graphics::mesh_lamp shelves_lamp ( int32_t kind, float x, float y, float z, uint64_t key );

	bool shelves_apart ( const graphics::mesh_light& light );

	bool shelves_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void shelves_crowd ( materials_case& one );

	void shelves_give_near_lamps_more ( check& report );

	void shelves_keep_places_as_the_eye_walks ( check& report );

	void shelves_fill_up_in_order ( check& report );

	void shelves_draw_only_what_changed ( check& report );

	void shelves_shade_under_every_lamp ( check& report );

	void shelves_match_on_the_graphics_card ( check& report );

	void shelves_tests ( suite& into );

}