#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "play/cels/playing/playing.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"
#include "workshop/shell/shell.h"

namespace tests {

	struct cels_bench : journal_bench {

		stock::text root;
		workshop::project project;
		workshop::action_registry registry;
		workshop::action_context at;
		uint64_t id = 0;
		world::entity one;

		~cels_bench ( );

	};

	bool cels_bench_start ( check& report, cels_bench& bench, const char* file );

	bool cels_act ( cels_bench& bench, const char* words );

	lathe::cels_2d cels_now ( const cels_bench& bench );

	lathe::sprite_2d cels_sprite ( const cels_bench& bench );

	stock::text cels_file ( const cels_bench& bench );

	void cels_run ( cels_bench& bench, float step, const char* clip );

	void cels_files_come_back_as_written ( check& report );

	void cels_say_what_is_wrong ( check& report );

	void cels_play_holds_ways_and_events ( check& report );

	void cels_show_cells_looks_and_pivots ( check& report );

	void cels_clips_fade_into_each_other ( check& report );

	void cels_carry_what_is_pegged ( check& report );

	void cels_actions_edit_the_file ( check& report );

	void cels_type_point ( check& report, workshop::shell& made, const char* now, const char* wanted );

	void cels_view_picks_points_by_name ( check& report );

	void cels_shapes_follow_the_frame ( check& report );

	void cels_aseprite_tags_become_clips ( check& report );

	void cels_types_match_the_sdk ( check& report );

	void cels_tests ( suite& into );

}