#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void conversions_bind_references ( check& report );

	void conversions_look_at_their_object ( check& report );

	void conversions_make_null_pointers ( check& report );

	void conversions_reach_copies_a_class_defaults ( check& report );

	void conversion_tests ( suite& into );

}