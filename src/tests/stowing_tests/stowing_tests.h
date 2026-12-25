#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void stowing_saves_a_project_and_makes_another ( check& report );

	void stowing_refuses_bad_and_taken_names ( check& report );

	void stowing_shows_on_the_start_page ( check& report );

	void stowing_tests ( suite& into );

}