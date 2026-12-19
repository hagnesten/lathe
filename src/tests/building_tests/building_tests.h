#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

namespace tests {

	struct building_asked {

		int32_t calls = 0;
		bool fresh = false;
		bool refuse = false;

	};

	bool building_fake ( void* given, bool fresh, stock::text& why );

	void building_actions_ask_the_editor_to_build ( check& report );

	void building_tests ( suite& into );

}