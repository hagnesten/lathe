#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/window/window/window.h"

#define TRIAL_TESTS_WAIT 5000000000ll
#define TRIAL_TESTS_STEP 5000000ll
#define TRIAL_TESTS_TOOLS "LATHE_TRIAL_TOOLS"
#define TRIAL_TESTS_MONITORS "LATHE_TRIAL_MONITORS"

namespace tests {

	bool trial_run ( const stock::text& tools, const char* program, const stock::list < stock::text >& arguments, stock::text& out );

	stock::text trial_monitors ( );

	stock::text trial_typed ( const os::window* on, int32_t wanted );

	void compositor_trial_shares_monitors_selections_and_compose ( check& report );

	void trial_tests ( suite& into );

}