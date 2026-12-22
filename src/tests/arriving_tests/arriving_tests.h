#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "sdk/lathe/lathe.h"
#include "tests/suite/suite.h"
#include "tests/animator_tests/animator_tests.h"

namespace tests {

	extern const char* const arriving_lunge;

	stock::vector3d arriving_place ( const animator_stage& stage );

	stock::vector3 arriving_faces ( const animator_stage& stage );

	void arriving_begin ( animator_stage& stage, const lathe::arrive_3d& to );

	void gestures_arrive_at_a_place ( check& report );

	void gestures_follow_a_moving_target_and_stop_short ( check& report );

	void gestures_turn_on_their_way_without_circling ( check& report );

	void gestures_arrive_under_a_turned_parent ( check& report );

	void arrivals_are_kept_in_files_and_edited ( check& report );

	void arriving_tests ( suite& into );

}