#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void divisions_by_constants_match_the_processor ( check& report );

	void divisions_by_constants_do_not_divide ( check& report );

	void dividing_tests ( suite& into );

}