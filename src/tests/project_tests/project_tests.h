#pragma once

#include "tests/suite/suite.h"
#include "workshop/project/project.h"

namespace tests {

	void project_reads_and_resolves_paths ( check& report );

	void project_refuses_mistakes ( check& report );

	void project_ships_from_the_editor ( check& report );

	void project_tests ( suite& into );

}