#pragma once

#include "tests/suite/suite.h"
#include "sound/effects/unit/unit.h"

#define EFFECTS_TESTS_RATE 48000

namespace tests {

	double effects_decibels ( double gain );

	double effects_sine_gain ( sound::biquad& filter, double frequency );

	void effects_filters_match_their_designed_response ( check& report );

	void effects_compressor_follows_its_curve_and_times ( check& report );

	void effects_reverb_decays_at_its_size ( check& report );

	void effects_delay_repeats_at_its_time ( check& report );

	void effects_chorus_swings_its_delay ( check& report );

	void effects_distortion_bends_by_its_curve ( check& report );

	void effects_pitch_runs_on_a_bus ( check& report );

	double effects_room_decay ( double frequency, const float* decays );

	void effects_room_rings_by_band ( check& report );

	void effects_units_glide_and_give_fixed_samples ( check& report );

	void effects_run_on_every_speaker ( check& report );

	void effects_tests ( suite& into );

}