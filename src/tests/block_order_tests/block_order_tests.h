#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	int32_t block_order_jumps ( const back_program& program, const char* name, bool in_loops );

	void loops_ask_at_their_end ( check& report );

	void blocks_run_into_the_next ( check& report );

	void block_order_tests ( suite& into );

}