#pragma once

#include "tests/suite/suite.h"
#include "world/links/smoothing/smoothing.h"

namespace tests {

	void smoothing_put ( world::world& in, world::entity one, double x, double y );

	void smoothing_mixes_place_turn_and_size ( check& report );

	void smoothing_draws_between_the_last_two_ticks ( check& report );

	void smoothing_play_keeps_the_tick_before ( check& report );

	void smoothing_a_turned_view_keeps_gliding ( check& report );

	void smoothing_tests ( suite& into );

}