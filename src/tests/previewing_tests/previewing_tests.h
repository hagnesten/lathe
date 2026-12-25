#pragma once

#include "tests/suite/suite.h"
#include "tests/journal_tests/journal_tests.h"
#include "workshop/shell/shell.h"

namespace tests {

	struct previewing_bench {

		journal_bench scene;
		workshop::action_registry registry;
		workshop::action_context at;
		workshop::shell made;
		workshop::project game;
		stock::list < uint8_t > bytes;
		fonts::face font;
		world::schedule plan;
		code::module_host host;
		graphics::canvas paint;

	};

	bool previewing_start ( previewing_bench& bench, check& report );

	void previewing_frame ( previewing_bench& bench, float x, float y, bool down );

	void previewing_click ( previewing_bench& bench, float x, float y );

	const gui::node* previewing_row ( const previewing_bench& bench, const char* words );

	void previewing_center ( const previewing_bench& bench, const char* path, float* out );

	void previewing_fits_every_screen_size ( check& report );

	void previewing_picks_widgets_by_click_and_list ( check& report );

	void previewing_uses_widgets_when_not_picking ( check& report );

	void previewing_folds_the_list ( check& report );

	void previewing_actions_list_pick_and_check ( check& report );

	void previewing_facts_share_columns ( check& report );

	void previewing_keeps_the_games_language ( check& report );

	void previewing_tests ( suite& into );

}