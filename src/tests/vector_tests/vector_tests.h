#pragma once

#include "tests/suite/suite.h"
#include "sdk/lathe/lathe.h"

namespace tests {

	struct borrowed_calls {

		lathe::engine made;
		const lathe::engine* before = lathe::engine_calls;

		borrowed_calls ( );

		~borrowed_calls ( );

	};

	bool vectors_meet ( lathe::vector3 a, lathe::vector3 b );

	void vectors_measure_and_turn ( check& report );

	void quaternions_turn_blend_and_face ( check& report );

	void vector_tests ( suite& into );

}