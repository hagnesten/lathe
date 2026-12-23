#pragma once

#include "tests/suite/suite.h"

#define THREAD_VARIABLE_ORDERS 4

namespace tests {

	stock::text thread_variables_source ( int32_t first, const char* use );

	bool thread_variables_printed ( const stock::text& program, stock::text& out, check& report );

	bool thread_variables_by_clang ( const stock::text& clang, const stock::text& given, const stock::text& program, check& report );

	void thread_variables_start_right_with_the_c_library ( check& report );

	void thread_variables_start_right_alone ( check& report );

	void thread_variable_tests ( suite& into );

}