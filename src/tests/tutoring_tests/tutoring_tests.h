#pragma once

#include "tests/suite/suite.h"
#include "workshop/tutoring/tutoring.h"

namespace tests {

	void tutoring_reads_steps ( check& report );

	void tutoring_follows_actions ( check& report );

	void tutoring_view_shows_the_step_and_marks_its_view ( check& report );

	void tutoring_tests ( suite& into );

}