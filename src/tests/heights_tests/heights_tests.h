#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/forming_tests/forming_tests.h"
#include "image/picture/picture.h"
#include "sdk/lathe/lathe.h"

#define HEIGHTS_TESTS_SIDE 5

namespace tests {

	enum class heights_form : uint8_t {

		SLOPE,
		FAR_EDGE,
		VALLEY,
		HOLED

	};

	bool heights_write ( const stock::text& root, heights_form form );

	world::entity heights_ground ( forming_bench& bench, lathe::vector3 size );

	float heights_drop ( world::world& game, float x, float z, lathe::vector3* normal );

	void heights_are_those_of_the_picture ( check& report );

	void heights_are_solid_all_over_but_in_holes ( check& report );

	void heights_hold_what_lies_on_them ( check& report );

	void heights_follow_their_file_and_size ( check& report );

	void heights_editor_adds_ground ( check& report );

	void heights_tests ( suite& into );

}