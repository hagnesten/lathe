#pragma once

#include "tests/suite/suite.h"
#include "models/swatches/swatches.h"

namespace tests {

	struct swatches_said {

		const char* path = nullptr;
		const char* stem = nullptr;
		models::swatch_role role = models::swatch_role::NONE;

	};

	void swatches_names_say_what_a_picture_holds ( check& report );

	void swatches_pictures_go_where_they_belong ( check& report );

	void swatches_make_materials_as_an_action ( check& report );

	void swatches_tests ( suite& into );

}