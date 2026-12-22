#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/linker/linker.h"

namespace tests {

	bool linux_object_reread ( const code::coff_object& from, code::coff_object& out, check& report );

	bool linux_object_run ( const stock::text& program, int32_t expected, check& report );

	void linux_objects_link_to_the_same_program ( check& report );

	void linux_objects_choose_one_definition ( check& report );

	void linux_objects_survive_damage ( check& report );

	void linux_objects_mix_with_those_of_clang ( check& report );

	void linux_object_tests ( suite& into );

}