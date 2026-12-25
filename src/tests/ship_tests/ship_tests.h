#pragma once

#include "tests/suite/suite.h"
#include "ship/player/player.h"

#define SHIP_TESTS_APART 20000000

namespace tests {

	void ship_manifests_read_back ( check& report );

	void ship_manifests_refuse_mistakes ( check& report );

	void ship_games_start_on_the_full_screen ( check& report );

	double ship_mover_x ( const ship::player_state& state, uint64_t id );

	void ship_bundles_run_on_their_own ( check& report );

	void ship_makes_a_server_without_pictures_or_sounds ( check& report );

	void ship_refuses_what_it_cannot_ship ( check& report );

	void ship_takes_the_full_engine_when_it_matches ( check& report );

	void ship_takes_what_the_game_uses ( check& report );

	void ship_takes_materials_whole ( check& report );

	void ship_packs_and_patches ( check& report );

	void ship_stamps_an_icon_into_a_program ( check& report );

	void ship_places_patterns_as_it_runs ( check& report );

	void ship_opens_other_scenes ( check& report );

	void ship_games_save_and_go_on ( check& report );

	void ship_tests ( suite& into );

}