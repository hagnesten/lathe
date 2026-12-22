#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/machines/machines.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"

#define MARKS_TEST_CLOSE 0.00001f

namespace tests {

	stock::text marks_machine ( const char* states, const char* transitions, const char* marks );

	void marks_keep_feet_in_step ( check& report );

	void marked_clips_keep_their_own_pace ( check& report );

	void marks_carry_over_transitions ( check& report );

	void marks_repeat_mirror_and_give_way ( check& report );

	void mirrored_clips_send_events_of_the_other_side ( check& report );

	void marks_tests ( suite& into );

}