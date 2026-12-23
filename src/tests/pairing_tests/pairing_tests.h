#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	int32_t pairing_count ( const back_program& program, const char* name, int32_t form );

	void neighbors_are_worked_out_together ( check& report );

	void neighbors_keep_their_order ( check& report );

	void halves_are_taken_out_where_they_are_used ( check& report );

	void pairing_tests ( suite& into );

}