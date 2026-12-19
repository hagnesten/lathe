#pragma once

#include "tests/suite/suite.h"
#include "workshop/presetting/presetting.h"

namespace tests {

	void presetting_reads_writes_and_places_lines ( check& report );

	void presetting_saves_applies_and_starts_new_components ( check& report );

	void presetting_view_lists_and_applies ( check& report );

	void presetting_tests ( suite& into );

}