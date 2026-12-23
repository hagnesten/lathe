#pragma once

#include "tests/language_tests/language_tests.h"

namespace tests {

	void virtual_bases_are_reached_while_objects_are_built ( check& report );

	void virtual_bases_sit_behind_hidden_offsets_on_windows ( check& report );

	void overloaded_virtuals_share_a_place_on_windows ( check& report );

	void destructors_are_called_by_class_name ( check& report );

	void virtual_base_tests ( suite& into );

}