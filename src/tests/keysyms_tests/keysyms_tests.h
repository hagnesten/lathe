#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void keysyms_pick_by_shift_lock_and_number_lock ( check& report );

	void keysyms_turn_into_text ( check& report );

	void keysyms_tests ( suite& into );

}