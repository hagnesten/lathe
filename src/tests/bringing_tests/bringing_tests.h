#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void bringing_unpacks_what_was_packed ( check& report );

	void bringing_refuses_a_damaged_program ( check& report );

	void bringing_tests ( suite& into );

}