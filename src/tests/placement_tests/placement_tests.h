#pragma once
#include "tests/suite/suite.h"

namespace tests {

	struct placed_section {

		const char* name = "";
		int32_t first = 0;
		bool code = false;

	};

	void placement_alignment_moves_and_pads_fields ( check& report );

	void placement_pack_limits_fields ( check& report );

	void placement_typedefs_carry_a_width_and_an_alignment ( check& report );

	void placement_one_member_can_be_packed ( check& report );

	void placement_packed_enums_take_the_smallest_type ( check& report );

	void placement_aligned_variables_start_on_their_boundary ( check& report );

	void placement_marks_are_checked ( check& report );

	void placement_sections_and_directives_reach_the_object ( check& report );

	void placement_a_program_can_bring_its_thread_directory ( check& report );

	void placement_tests ( suite& into );

}