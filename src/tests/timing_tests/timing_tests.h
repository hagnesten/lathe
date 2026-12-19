#pragma once

#include "tests/suite/suite.h"
#include "play/timing/timing.h"

namespace tests {

	double timing_fall ( int32_t rate, int64_t& ticks, int32_t& seen_rate, double& seen_step );

	void timing_settings_read_write_and_refuse ( check& report );

	void timing_paces_ticks_by_rate_and_speed ( check& report );

	void timing_projects_and_games_keep_their_rate ( check& report );

	void timing_play_runs_at_the_project_rate ( check& report );

	void timing_tests ( suite& into );

}