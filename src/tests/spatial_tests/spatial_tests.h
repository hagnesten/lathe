#pragma once

#include "tests/suite/suite.h"
#include "play/hearing/hearing.h"
#include "sound/effects/bands/bands.h"

#define SPATIAL_TESTS_RATE 48000
#define SPATIAL_TESTS_FRAMES 48000

namespace tests {

	double spatial_tone_gain ( const sound::band_levels& levels, double frequency );

	double spatial_loss ( float level );

	world::entity spatial_wall ( world::world& game, stock::vector3d place, stock::vector3 size, uint32_t kind );

	void spatial_bands_sum_to_the_whole ( check& report );

	void spatial_air_dulls_far_sounds ( check& report );

	void spatial_walls_lose_by_weight ( check& report );

	void spatial_walls_count_every_part_of_a_body_and_of_a_ship ( check& report );

	void spatial_walls_muffle_an_emitter ( check& report );

	void spatial_paths_bend_round_a_corner ( check& report );

	void spatial_paths_follow_a_door ( check& report );

	void spatial_box ( world::world& game, uint32_t kind, bool roof );

	void spatial_echoes_match_a_known_room ( check& report );

	void spatial_echoes_turn_on_a_room ( check& report );

	void spatial_echo_points_bake_in_the_editor ( check& report );

	void spatial_ambience_shares_by_priority ( check& report );

	void spatial_ambience_fades_from_place_to_place ( check& report );

	void spatial_tests ( suite& into );

}