#pragma once

#include "stock/containers/list/list.h"
#include "sound/sources/clip/clip.h"
#include "tests/suite/suite.h"

#define ENCODING_TESTS_RATE 48000

namespace tests {

	void encoding_tones ( sound::clip& out, int32_t channels, int32_t frames, double loudness );

	double encoding_tone_level ( const sound::clip& from, int32_t channel, double hertz );

	double encoding_noise_ratio ( const sound::clip& from, const sound::clip& made );

	void encoding_transform_goes_there_and_back ( check& report );

	void encoding_pages_hold_packets_of_any_size ( check& report );

	void encoding_tones_come_back_close ( check& report );

	void encoding_quality_trades_size_for_noise ( check& report );

	void encoding_keeps_every_length_and_silence ( check& report );

	void encoding_speakers_stay_where_they_were ( check& report );

	void encoding_an_attack_has_no_noise_before_it ( check& report );

	void encoding_adpcm_takes_a_quarter ( check& report );

	void encoding_loops_stay_on_their_samples ( check& report );

	void encoding_settings_choose_how_a_sound_is_kept ( check& report );

	void encoding_tests ( suite& into );

}