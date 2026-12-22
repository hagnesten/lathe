#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"
#include "workshop/actions/actions.h"

namespace tests {

	struct dopesheet_bench {

		journal_bench bench;
		workshop::action_registry registry;
		workshop::action_context at;
		uint64_t hero = 0;
		uint64_t arm = 0;
		uint64_t hand = 0;
		uint64_t clip = 0;

	};

	void dopesheet_start ( dopesheet_bench& made );

	stock::text dopesheet_run ( dopesheet_bench& made, const char* line );

	float dopesheet_angle ( const journal_bench& bench, uint64_t id );

	const gui::node* dopesheet_view ( const workshop::shell& made );

	void dopesheet_clip_actions_write_keys_and_undo ( check& report );

	void dopesheet_clips_refuse_what_they_cannot_key ( check& report );

	void dopesheet_view_scrubs_and_poses_the_scene ( check& report );

	void dopesheet_view_moves_curves_and_deletes_keys ( check& report );

	void dopesheet_records_scene_drags_as_keys ( check& report );

	void dopesheet_plays_the_clip_without_playing_the_game ( check& report );

	void dopesheet_boxes_copies_and_pastes_keys ( check& report );

	void dopesheet_zooms_where_the_pointer_is ( check& report );

	void dopesheet_keys_copy_into_another_clip ( check& report );

	void dopesheet_tests ( suite& into );

}