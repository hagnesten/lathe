#pragma once

#include "stock/essentials/integers/integers.h"
#include "sound/effects/biquad/biquad.h"

#define LOUDNESS_PARTS 30
#define LOUDNESS_PARTS_NOW 4
#define LOUDNESS_PARTS_SECOND 10
#define LOUDNESS_SILENT -100.0f
#define LOUDNESS_GATE -70.0
#define LOUDNESS_BELOW -10.0
#define LOUDNESS_OFFSET -0.691
#define LOUDNESS_BINS 900
#define LOUDNESS_SIDE 1.41
#define LOUDNESS_BIN 0.1

namespace sound {

	struct loudness {

		int32_t channels = 0;
		int32_t part_frames = 0;
		int32_t filled = 0;
		int32_t parts = 0;
		double sum = 0.0;
		double powers [ LOUDNESS_PARTS ] = { };
		biquad head;
		biquad rumble;
		int64_t counts [ LOUDNESS_BINS ] = { };
		double totals [ LOUDNESS_BINS ] = { };

	};

	void loudness_start ( loudness& meter, int32_t channels, int32_t sample_rate );

	void loudness_take ( loudness& meter, float* const* planes, int32_t frames );

	void loudness_part ( loudness& meter );

	float loudness_over ( const loudness& meter, int32_t parts );

	float loudness_whole ( const loudness& meter );

	double loudness_gated ( const loudness& meter, double least );

	double loudness_of ( double power );

	double loudness_weight ( int32_t channel, int32_t channels );

}