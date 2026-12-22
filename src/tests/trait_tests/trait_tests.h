#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void traits_name_what_a_type_is ( check& report );

	void traits_know_how_a_class_is_copied ( check& report );

	void traits_convert_as_the_language_does ( check& report );

	void traits_report_what_they_cannot_answer ( check& report );

	void parentheses_fill_aggregates ( check& report );

	void traits_compare_layouts ( check& report );

	void sequences_and_elements_come_from_packs ( check& report );

	void trait_tests ( suite& into );

}