#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"
#include "code/compile/back/machine/machine.h"

namespace tests {

	const code::ir_function& repeats_function ( const back_program& program, const char* name );

	int32_t repeats_count ( const back_program& program, const char* name, code::ir_op op );

	int32_t repeats_addresses_made ( const back_program& program, const char* name );

	void repeated_work_is_done_once ( check& report );

	void repeated_reads_see_every_write ( check& report );

	void addresses_fold_into_the_access ( check& report );

	void unread_work_is_left_out ( check& report );

	void repeats_tests ( suite& into );

}