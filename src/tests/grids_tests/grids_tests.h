#pragma once

#include "content/grids/grids.h"
#include "tests/suite/suite.h"

#define GRIDS_FUZZ 4000

namespace tests {

	bool grids_open ( const char* path, const char* words, content::grid& out, stock::text& why );

	stock::text grids_said ( const content::grid& of );

	void grids_read_four_formats ( check& report );

	void grids_write_what_they_read ( check& report );

	void grids_keep_lists_and_gaps ( check& report );

	void grids_say_what_is_wrong ( check& report );

	void grids_survive_damage ( check& report );

	void grids_tests ( suite& into );

}