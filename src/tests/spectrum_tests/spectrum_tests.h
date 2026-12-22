#pragma once

#include "tests/suite/suite.h"
#include "sound/spectrum/fourier/fourier.h"
#include "sound/effects/shifter/shifter.h"

#define SPECTRUM_TESTS_RATE 48000

namespace tests {

	double spectrum_tone_level ( const float* plane, int32_t frames, double hertz );

	double spectrum_tone_hertz ( const float* plane, int32_t frames, double near );

	void spectrum_matches_the_sum_it_stands_for ( check& report );

	void spectrum_goes_there_and_back ( check& report );

	void spectrum_shifter_moves_pitch_alone ( check& report );

	void spectrum_shifter_keeps_sides_and_passes_untouched ( check& report );

	void spectrum_tests ( suite& into );

}