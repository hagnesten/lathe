#pragma once

#include "tests/suite/suite.h"

#define LATENCY_TESTS_RATE 48000

namespace tests {

	void latency_follows_an_uneven_device ( check& report );

	void latency_ticks_go_by_the_sound ( check& report );

	void latency_clicks_on_the_frame ( check& report );

	void latency_finds_how_late_a_player_taps ( check& report );

	void latency_moves_what_is_heard ( check& report );

	void latency_tests ( suite& into );

}