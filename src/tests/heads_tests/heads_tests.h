#pragma once

#include "tests/suite/suite.h"

#define HEADS_TESTS_RATE 48000

namespace tests {

	void heads_delay_and_shade_the_far_ear ( check& report );

	void heads_tell_front_from_back_and_up ( check& report );

	void heads_play_a_voice_from_its_side ( check& report );

	void heads_go_on_and_off_without_a_step ( check& report );

	void heads_tests ( suite& into );

}