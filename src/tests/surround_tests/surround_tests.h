#pragma once

#include "tests/suite/suite.h"
#include "stock/math/vectors/vectors.h"

#define SURROUND_TESTS_RATE 48000

namespace tests {

	stock::vector3 surround_toward ( float angle, float height );

	void surround_points_add_up ( check& report );

	void surround_turns_with_the_listener ( check& report );

	void surround_reaches_the_right_speakers ( check& report );

	void surround_reaches_each_ear ( check& report );

	void surround_turns_without_a_step ( check& report );

	void surround_fills_a_place ( check& report );

	void surround_tests ( suite& into );

}