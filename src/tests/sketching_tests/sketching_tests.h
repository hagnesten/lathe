#pragma once

#include "tests/suite/suite.h"
#include "ship/bundle/bundle.h"
#include "ship/player/player.h"
#include "workshop/project/project.h"

namespace tests {

	bool sketching_play ( check& report, const workshop::project& game, const stock::text& root, ship::ship_request& asked, const code::toolset& tools, const char* extra, ship::player_state& played );

	void sketching_code_builds_and_runs ( check& report );

	bool sketching_match_open ( check& report, const char* test, const char* board, stock::text& root, ship::player_state& played );

	void sketching_match_plays_its_rounds ( check& report );

	void sketching_match_brings_players_back ( check& report );

	void sketching_refuses_bad_names_and_places ( check& report );

	void sketching_content_view_makes_code ( check& report );

	void sketching_tests ( suite& into );

}