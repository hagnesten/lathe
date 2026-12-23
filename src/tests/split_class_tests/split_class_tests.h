#pragma once

#include "tests/suite/suite.h"
#include "tests/compile_back_tests/compile_back_tests.h"

namespace tests {

	int32_t split_class_slots ( const back_program& program, const char* name );

	void small_classes_stay_out_of_memory ( check& report );

	void split_classes_keep_their_meaning ( check& report );

	void split_classes_are_cleared_and_copied_in_part ( check& report );

	void whole_copies_stay_in_one_piece ( check& report );

	void split_class_tests ( suite& into );

}