#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void several_packs_follow_each_other ( check& report );

	void fixed_conditions_drop_the_other_branch ( check& report );

	void constructors_hold_constraints ( check& report );

	void unions_start_only_an_initialized_member ( check& report );

	void decltype_starts_a_name ( check& report );

	void templates_are_arguments ( check& report );

	void null_pointers_are_arguments ( check& report );

	void null_member_pointers_match_msvc ( check& report );

	void friend_templates_are_told_apart_by_their_spelling ( check& report );

	void unmade_results_need_no_definition ( check& report );

	void library_built_ins_are_found_everywhere ( check& report );

	void class_templates_are_deduced_whatever_came_before ( check& report );

	void static_data_of_imported_classes_is_imported ( check& report );

	void library_form_tests ( suite& into );

}