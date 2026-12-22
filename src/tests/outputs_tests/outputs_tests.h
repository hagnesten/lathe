#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void outputs_place_a_direction_on_the_speakers ( check& report );

	void outputs_fold_onto_other_speakers ( check& report );

	void outputs_place_voices_and_move_them ( check& report );

	void outputs_change_device_without_a_break ( check& report );

	void outputs_mix_a_game_for_its_speakers ( check& report );

	void outputs_follow_the_system ( check& report );

	void outputs_are_set_in_the_mixer_view ( check& report );

	void outputs_tests ( suite& into );

}