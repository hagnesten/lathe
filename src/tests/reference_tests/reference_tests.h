#pragma once

#include "tests/suite/suite.h"
#include "code/reflect/reference/reference.h"

namespace tests {

	bool reference_prepare ( const char* test, stock::text& sdk, code::reference_page& page, check& report );

	void reference_describes_every_name ( check& report );

	void reference_page_matches_the_headers ( check& report );

	void reference_tests ( suite& into );

}