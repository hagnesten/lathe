#pragma once

#include "tests/suite/suite.h"
#include "workshop/contrasting/contrasting.h"

namespace tests {

	stock::text contrasting_said ( check& report, const char* file, const char* before, const char* after );

	void contrasting_compares_material_graphs ( check& report );

	void contrasting_compares_state_machines ( check& report );

	void contrasting_refuses_what_it_cannot_read ( check& report );

	void contrasting_opens_from_git_changes ( check& report );

	void contrasting_tests ( suite& into );

}