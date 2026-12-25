#pragma once

#include "tests/suite/suite.h"
#include "program/outposts/outposts.h"

namespace tests {

	void outposts_fit_a_connected_screen ( check& report );

	void outposts_carry_the_mouse_between_windows ( check& report );

	void outposts_follow_their_windows ( check& report );

	void outposts_tests ( suite& into );

}