#pragma once

#include "tests/suite/suite.h"
#include "stock/strings/text/text.h"
#include "workshop/adopting/adopting.h"
#include "workshop/journal/journal.h"
#include "world/scenes/scenes.h"
#include "world/lines/lines.h"
#include "world/world/world.h"

namespace tests {

	struct adopting_bench {

		world::world game;
		world::scene_set set;
		workshop::document doc;
		uint32_t scene = SCENE_NONE;

	};

	bool adopting_start ( adopting_bench& bench, const char* text );

	stock::text adopting_text ( const adopting_bench& bench );

	bool adopting_holds ( const adopting_bench& bench, const char* line );

	void adopting_takes_only_what_changed ( check& report );

	void adopting_makes_and_removes_whole_families ( check& report );

	void adopting_keeps_what_the_user_did ( check& report );

	void adopting_refuses_what_does_not_read ( check& report );

	void adopting_survives_random_changes ( check& report );

	void adopting_runs_in_the_open_editor ( check& report );

	void adopting_tests ( suite& into );

}