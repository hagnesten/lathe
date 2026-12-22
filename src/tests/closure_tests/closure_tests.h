#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void closures_reach_through_lambdas ( check& report );

	void closures_start_their_own_captures ( check& report );

	void closures_with_templates_call_like_members ( check& report );

	void closures_live_outside_functions ( check& report );

	void closures_refuse_wrong_captures ( check& report );

	void closure_tests ( suite& into );

}