#pragma once

#include "tests/suite/suite.h"
#include "sound/analysis/loudness/loudness.h"
#include "sound/analysis/onsets/onsets.h"

#define ANALYSIS_TESTS_RATE 48000

namespace tests {

	void analysis_tone ( sound::loudness& meter, double hertz, float amplitude, int32_t channels, double seconds );

	void analysis_loudness_reads_known_tones ( check& report );

	void analysis_loudness_leaves_out_the_quiet_parts ( check& report );

	void analysis_bands_hold_the_level_of_a_tone ( check& report );

	void analysis_strikes_are_found_where_they_fall ( check& report );

	void analysis_listens_to_a_bus ( check& report );

	void analysis_tests ( suite& into );

}