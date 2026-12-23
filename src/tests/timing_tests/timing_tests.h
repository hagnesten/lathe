#pragma once

#include "tests/suite/suite.h"
#include "play/timing/timing.h"

namespace tests {

	struct timing_pauser {

		int32_t runs = 0;
		int64_t from = 0;
		int64_t to = 0;

	};

	double timing_fall ( int32_t rate, int64_t& ticks, int32_t& seen_rate, double& seen_step );

	void timing_settings_read_write_and_refuse ( check& report );

	void timing_paces_ticks_by_rate_and_speed ( check& report );

	void timing_projects_and_games_keep_their_rate ( check& report );

	void timing_play_runs_at_the_project_rate ( check& report );

	void timing_count_runs ( world::system_context& context );

	void timing_systems_run_at_their_own_rate ( check& report );

	void timing_toggle_pause ( world::system_context& context );

	void timing_games_pause_and_slow_themselves ( check& report );

	void timing_system_rules_are_kept_and_applied ( check& report );

	void timing_system_set_writes_the_project ( check& report );

	uint64_t timing_play_seed ( int64_t seed, uint64_t authored_seed );

	void timing_seed_is_kept_and_reaches_the_game ( check& report );

	int32_t timing_play_joints ( int32_t joints, int32_t authored_joints );

	void timing_posed_joints_are_kept_and_reach_the_game ( check& report );

	void timing_tests ( suite& into );

}