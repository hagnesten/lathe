#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void drives_read_and_write_back ( check& report );

	void drives_refuse_at_their_line ( check& report );

	void drives_bend_between_their_points ( check& report );

	void drives_follow_a_value_a_level_and_time ( check& report );

	void drives_are_made_in_the_mixer_view ( check& report );

	void drives_tests ( suite& into );

}