#pragma once

#include "tests/suite/suite.h"
#include "sound/effects/convolver/convolver.h"

#define CONVOLVER_TESTS_RATE 48000

namespace tests {

	void convolver_sums_every_echo ( check& report );

	void convolver_fits_the_recording_to_the_mixer ( check& report );

	void convolver_plays_through_a_file_from_the_mixer ( check& report );

	void convolver_tests ( suite& into );

}