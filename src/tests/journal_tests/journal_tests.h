#pragma once

#include "tests/suite/suite.h"
#include "tests/scene_tests/scene_tests.h"
#include "workshop/journal/journal.h"

namespace tests {

	struct journal_bench {

		world::world game;
		world::scene_set set;
		scene_test_types types;
		uint32_t scene = 0;
		workshop::document doc;

	};

	void journal_bench_start ( journal_bench& bench );

	stock::text journal_text ( const journal_bench& bench );

	void journal_undoes_and_redoes_every_change ( check& report );

	void journal_undoing_a_destroy_brings_back_the_links_to_it ( check& report );

	void journal_groups_a_drag_into_one_step ( check& report );

	void journal_tracks_the_saved_point ( check& report );

	void journal_refuses_bad_changes ( check& report );

	void journal_tests ( suite& into );

}