#pragma once

#include "tests/suite/suite.h"
#include "tests/figures_tests/figures_tests.h"
#include "fonts/file/face/face.h"
#include "workshop/shell/shell.h"

namespace tests {

	struct rehearsing_bench {

		figures_bench made;
		workshop::shell shell;
		stock::list < uint8_t > bytes;
		fonts::face font;
		bool fine = false;

	};

	bool rehearsing_bench_open ( check& report, rehearsing_bench& bench );

	int32_t rehearsing_state ( const workshop::rehearsal& kept );

	const gui::node* rehearsing_view ( const workshop::shell& made, gui::viewport_draw draw );

	void rehearsals_play_a_machine_beside_the_scene ( check& report );

	void rehearsals_follow_the_character_and_keep_going ( check& report );

	void rehearsals_have_their_own_camera ( check& report );

	void rehearsals_take_the_characters_goals_along ( check& report );

	void rehearsing_tests ( suite& into );

}