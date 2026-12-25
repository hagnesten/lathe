#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void sketching_code_builds_and_runs ( check& report );

	void sketching_refuses_bad_names_and_places ( check& report );

	void sketching_content_view_makes_code ( check& report );

	void sketching_tests ( suite& into );

}