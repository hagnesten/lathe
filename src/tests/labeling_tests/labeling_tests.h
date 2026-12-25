#pragma once

#include "tests/suite/suite.h"
#include "world/types/types.h"

namespace tests {

	world::field_record* labeling_field ( world::type_registry& types, const char* type, const char* field );

	void labeling_reads_ranges_units_and_tips ( check& report );

	void labeling_reads_what_a_save_leaves_out ( check& report );

	void labeling_reaches_the_engine ( check& report );

	void labeling_shows_in_the_inspector ( check& report );

	void labeling_tests ( suite& into );

}