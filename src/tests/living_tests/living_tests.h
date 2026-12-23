#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	struct living_try {

		float time = 0.0f;
		int32_t wanted = 0;
		const char* words = nullptr;

	};

	bool living_begin ( check& report, materials_case& one );

	void living_add ( materials_case& one, const char* file, float own, int32_t size, float rate );

	void living_pictures_grow_from_step_to_step ( check& report );

	void living_pictures_read_their_neighbors ( check& report );

	void living_pictures_say_what_is_wrong ( check& report );

	void living_pictures_come_from_the_components ( check& report );

	bool living_seen_fill ( graphics::canvas& paint, gpu::commands list, void* given );

	void living_cameras_draw_into_pictures ( check& report );

	void living_cameras_with_pictures_stay_off_the_screen ( check& report );

	void living_pictures_match_on_the_graphics_card ( check& report );

	void living_tests ( suite& into );

}