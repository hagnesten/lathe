#pragma once

#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	int32_t gathering_writes ( const back_program& program, const char* name );

	void constant_writes_are_gathered ( check& report );

	void gathered_writes_keep_their_order ( check& report );

	void gathering_tests ( suite& into );

}