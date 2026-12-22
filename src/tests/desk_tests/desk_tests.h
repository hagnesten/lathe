#pragma once

#include "tests/suite/suite.h"
#include "sound/mixing/desk/desk.h"
#include "sound/mixing/rig/rig.h"

namespace tests {

	bool desk_from ( const char* letters, sound::desk& out, stock::text& why );

	float desk_level ( sound::mixer& mix, int32_t frames );

	void desk_reads_buses_sends_and_settings ( check& report );

	void desk_writes_what_it_reads ( check& report );

	void desk_reports_problems_at_their_line ( check& report );

	void desk_reads_moods_and_lays_them_on ( check& report );

	void rig_plays_voices_through_the_file_buses ( check& report );

	void rig_reload_keeps_voices_and_reshapes_the_tree ( check& report );

	void mixer_closes_and_moves_buses ( check& report );

	void desk_is_named_by_the_project_and_the_shipped_game ( check& report );

	void desk_reads_effects_and_their_mistakes ( check& report );

	void rig_runs_effects_from_the_file ( check& report );

	void rig_ducks_a_bus_under_its_key ( check& report );

	void rig_changes_effects_without_clicks ( check& report );

	void mixer_lets_silent_effects_rest ( check& report );

	float desk_roughest ( sound::mixer& mix, int32_t frames, float& last );

	void desk_tests ( suite& into );

}