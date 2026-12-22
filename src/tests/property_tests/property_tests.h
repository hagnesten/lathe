#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "animation/clips/clips.h"
#include "workshop/actions/actions.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/resting/resting.h"

namespace tests {

	struct property_bench {

		journal_bench bench;
		workshop::action_registry registry;
		workshop::animation_state view;
		workshop::dock_layout layout;
		workshop::action_context at;
		uint64_t door = 0;
		uint64_t lamp = 0;
		uint64_t clip = 0;

	};

	void property_start ( property_bench& made );

	stock::text property_run ( property_bench& made, const char* line );

	stock::text property_line ( const char* action, uint64_t id, const char* rest );

	float property_value ( const property_bench& made, uint64_t id, const char* field );

	int32_t property_track ( const property_bench& made, animation::clip_data& data, const char* field );

	void property_names_reach_numbers_and_refuse_the_rest ( check& report );

	void property_tracks_play_and_fade ( check& report );

	void property_turns_pass_a_half_turn_and_a_quarter_pitch ( check& report );

	void property_edits_while_recording_write_only_keys ( check& report );

	void property_preview_is_never_saved ( check& report );

	void property_key_button_keys_one_field ( check& report );

	void property_morphs_are_keyed_by_name ( check& report );

	void property_tests ( suite& into );

}