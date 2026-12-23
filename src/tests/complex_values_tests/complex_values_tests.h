#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void complex_values_compute ( check& report );

	void complex_values_convert ( check& report );

	void complex_values_reach_infinity ( check& report );

	void complex_values_have_names ( check& report );

	void complex_values_are_refused_with_reasons ( check& report );

	void complex_values_tests ( suite& into );

}