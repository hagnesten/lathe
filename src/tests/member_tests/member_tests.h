#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void bitfields_hold_their_bits ( check& report );

	void bitfields_share_units_by_the_rules_of_the_system ( check& report );

	void bitfields_convert_and_compare_as_values ( check& report );

	void nameless_members_reach_their_fields ( check& report );

	void constructors_name_bases_and_nameless_members ( check& report );

	void base_lists_expand_packs ( check& report );

	void references_bind_in_calls_and_returns ( check& report );

	void bitfields_have_no_address ( check& report );

	void explicit_follows_its_condition ( check& report );

	void value_parameters_drop_candidates ( check& report );

	void friends_belong_to_the_namespace_around ( check& report );

	void later_declarations_keep_default_arguments ( check& report );

	void member_tests ( suite& into );

}