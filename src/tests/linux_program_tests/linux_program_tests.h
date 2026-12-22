#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/linker/linker.h"

namespace tests {

	bool linux_program_make ( const char* letters, const stock::text& path, code::link_kind kind, check& report );

	void linux_programs_have_sound_headers ( check& report );

	void linux_programs_start_run_and_end ( check& report );

	void linux_libraries_start_and_are_searched ( check& report );

	void linux_program_tests ( suite& into );

}