#pragma once

#include "tests/suite/suite.h"
#include "sound/sources/clip/clip.h"

#define VORBIS_TESTS_RATE 44100
#define VORBIS_TESTS_FRAMES 22050
#define VORBIS_TESTS_EDGE 2048
#define VORBIS_TESTS_FUZZ 400

namespace tests {

	double vorbis_noise_ratio ( const sound::clip& made, int32_t channel, double tone, double loudness );

	void vorbis_decodes_tones_close_to_the_source ( check& report );

	void vorbis_checks_pages_and_survives_damage ( check& report );

	void vorbis_reads_floats_codewords_and_the_inverse_transform ( check& report );

	void vorbis_tests ( suite& into );

}