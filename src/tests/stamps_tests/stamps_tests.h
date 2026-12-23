#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "workshop/brushes/brushes.h"
#include "workshop/project/project.h"

#define STAMPS_TEST_CELLS 4096

namespace tests {

	struct stamps_bench {

		journal_bench doc;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::project game;
		workshop::tile_brush brush;
		workshop::dock_layout layout;
		workshop::handle_choice handles;
		stock::text root;
		stock::text file;
		stock::text named;
		world::entity map;

		~stamps_bench ( );

	};

	bool stamps_bench_start ( check& report, stamps_bench& bench, const char* rules );

	workshop::action_result stamps_run ( stamps_bench& bench, const char* command );

	uint32_t stamps_cell ( const stamps_bench& bench, int32_t x, int32_t y );

	stock::text stamps_file_text ( const stamps_bench& bench );

	void stamps_lines_come_back_as_written ( check& report );

	void stamps_lines_say_what_is_wrong ( check& report );

	void stamps_are_taken_kept_placed_and_removed ( check& report );

	void stamps_come_from_the_sheet ( check& report );

	void stamps_scatter_by_chance_and_stay_put ( check& report );

	void stamps_fill_as_a_pattern ( check& report );

	void stamps_keep_their_rows_on_hexagons ( check& report );

	void stamps_drag_in_the_scene_view ( check& report );

	void stamps_tests ( suite& into );

}