#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"

namespace tests {

	struct filters_try {

		int32_t count = 0;
		float share = 1.0f;
		bool turned = false;
		int32_t wanted = 0;
		const char* words = "";

	};

	bool filters_begin ( check& report, materials_case& one );

	void filters_add ( materials_case& one, const char* file, bool light, float share );

	void filters_change_the_picture ( check& report );

	void filters_change_the_light ( check& report );

	void filters_know_how_far_things_are ( check& report );

	void filters_are_painted_by_graphs ( check& report );

	void filters_know_what_is_marked ( check& report );

	void filters_marks_come_from_the_components ( check& report );

	void filters_say_what_is_wrong ( check& report );

	void filters_come_from_the_components ( check& report );

	void filters_match_on_the_graphics_card ( check& report );

	void filters_tests ( suite& into );

}