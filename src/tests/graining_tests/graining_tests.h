#pragma once

#include "tests/suite/suite.h"
#include "tests/materials_tests/materials_tests.h"
#include "stock/containers/list/list.h"

namespace tests {

	bool graining_begin ( check& report, materials_case& one );

	void graining_measure ( const stock::list < uint8_t >& pixels, double& mean, double& deviation, double& beside );

	void graining_lies_over_the_middle_tones ( check& report );

	void graining_changes_24_times_a_second ( check& report );

	void graining_matches_on_the_graphics_card ( check& report );

	void graining_tests ( suite& into );

}