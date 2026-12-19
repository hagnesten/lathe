#pragma once

#include "tests/suite/suite.h"

namespace tests {

	void pacing_counts_frames_and_keeps_time ( check& report );

	void pacing_game_view_sets_stats_and_rate ( check& report );

	void pacing_game_view_takes_aspect_presets ( check& report );

	void pacing_tests ( suite& into );

}