#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

namespace tests {

	bool makers_launch_told ( const stock::text& program, const stock::text& arguments, stock::text& why );

	bool makers_launch_fine ( const stock::text& program, const stock::text& arguments, stock::text& why );

	void makers_open_files_in_their_program ( check& report );

	void makers_are_kept_and_shown ( check& report );

	void makers_tests ( suite& into );

}