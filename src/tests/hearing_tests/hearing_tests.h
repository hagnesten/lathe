#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "play/hearing/hearing.h"

#define HEARING_TESTS_FRAMES 4800

namespace tests {

	void hearing_tone_file ( const stock::text& path );

	void hearing_energy ( play::hearing_state& state, float& left, float& right );

	void hearing_shapes_by_distance_and_side ( check& report );

	void hearing_falls_off_by_the_chosen_curve ( check& report );

	void hearing_bends_pitch_by_motion ( check& report );

	void hearing_hears_with_every_listener ( check& report );

	void hearing_plays_emitters_where_they_are ( check& report );

	void hearing_plays_sounds_from_game_code ( check& report );

	void hearing_takes_up_a_changed_file ( check& report );

	void hearing_write ( const stock::text& path, const char* letters );

	void hearing_reads_the_mixer_file_and_reloads_it ( check& report );

	void hearing_routes_emitters_by_their_bus ( check& report );

	void hearing_wait_for_music ( const play::hearing_state& state, int32_t frames );

	void hearing_music_loops_and_crossfades ( check& report );

	void hearing_music_plays_out_of_a_pack ( check& report );

	void hearing_blends_into_a_mood_and_back ( check& report );

	void hearing_sound_3d_has_the_sdk_layout ( check& report );

	void hearing_goes_on_without_a_sound_device ( check& report );

	void hearing_notes_keep_place_pace_and_moment ( check& report );

	void hearing_tests ( suite& into );

}