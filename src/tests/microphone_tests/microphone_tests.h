#pragma once

#include "tests/suite/suite.h"
#include "play/microphone/microphone.h"

namespace tests {

	void microphone_say ( play::microphone& one, int32_t count, int32_t channels, float level, double hertz, double& phase );

	void microphone_keeps_the_last_seconds ( check& report );

	void microphone_is_heard_through_a_drifting_clock ( check& report );

	void microphone_catches_up_after_a_stall ( check& report );

	void microphone_opens_only_in_a_run_with_sound ( check& report );

	void microphone_tests ( suite& into );

}