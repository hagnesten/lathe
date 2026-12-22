#pragma once

#include "tests/suite/suite.h"

namespace tests {

	bool linux_program_make ( const char* letters, const stock::text& path, check& report );

	void linux_programs_have_sound_headers ( check& report );

	void linux_programs_start_run_and_end ( check& report );

	void linux_program_tests ( suite& into );

}