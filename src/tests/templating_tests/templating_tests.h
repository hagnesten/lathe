#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"

namespace tests {

	void templating_builtins_load_as_scenes ( check& report );

	void templating_makes_scenes_and_keeps_templates ( check& report );

	void templating_new_scene_panel_picks_and_names ( check& report );

	bool templating_open_test ( void* given, const char* path, stock::text& why );

	void templating_tests ( suite& into );

}