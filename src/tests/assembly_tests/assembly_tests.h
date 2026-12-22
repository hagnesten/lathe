#pragma once

#include "tests/suite/suite.h"

namespace tests {

	struct assembly_case {

		const char* letters = "";
		const char* bytes = "";

	};

	void assembly_lines_become_the_manuals_bytes ( check& report );

	void assembly_lines_that_make_no_sense_are_refused ( check& report );

	void assembly_reads_and_writes_variables ( check& report );

	void naked_functions_hold_only_their_assembly ( check& report );

	void assembly_statements_are_checked ( check& report );

	void assembly_tests ( suite& into );

}