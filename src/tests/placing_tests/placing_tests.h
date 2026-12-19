#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

namespace tests {

	void placing_makes_entities_from_files ( check& report );

	void placing_drags_from_content_into_the_scene ( check& report );

	bool placing_files ( const stock::text& game );

	void placing_tests ( suite& into );

}