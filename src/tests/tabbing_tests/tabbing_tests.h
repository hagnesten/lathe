#pragma once

#include "tests/suite/suite.h"
#include "workshop/shell/shell.h"

namespace tests {

	void tabbing_tabs_shrink_to_icons_when_they_do_not_fit ( check& report );

	void tabbing_frames ( workshop::shell& made, float width, float height, int32_t count );

	int32_t tabbing_icons ( const workshop::shell& made, bool& shown_kept );

	void tabbing_tests ( suite& into );

}