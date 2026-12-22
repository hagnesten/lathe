#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void compile_command_reads_options_from_a_file ( check& report );

	void compile_command_refuses_wrong_options ( check& report );

	void compile_command_tests ( suite& into );

}