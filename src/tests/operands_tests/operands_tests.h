#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	bool operands_selected ( const back_program& program, const char* name, code::machine_function& made );

	int32_t operands_count ( const back_program& program, const char* name, code::machine_op op );

	int32_t operands_loaded ( const back_program& program, const char* name );

	void values_are_read_where_they_are_used ( check& report );

	void values_are_read_before_they_change ( check& report );

	void addresses_take_two_registers_and_an_offset ( check& report );

	void comparisons_are_asked_once ( check& report );

	void numbers_are_told_from_none_in_one_jump ( check& report );

	void small_numbers_are_compared_as_they_are ( check& report );

	void shared_addresses_are_worked_out_once ( check& report );

	void numbers_change_where_they_are_kept ( check& report );

	void operands_tests ( suite& into );

}