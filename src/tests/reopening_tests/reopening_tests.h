#pragma once

#include "tests/suite/suite.h"
#include "program/reopening/reopening.h"

namespace tests {

	void reopening_keeps_the_window_place ( check& report );

	void reopening_fits_a_connected_screen ( check& report );

	void reopening_waits_for_a_change_to_settle ( check& report );

	void reopening_tests ( suite& into );

}