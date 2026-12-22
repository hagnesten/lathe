#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define MASKING_BAND 0.5
#define MASKING_BANDS_MOST 80
#define MASKING_ABOVE 12.0
#define MASKING_BELOW 27.0
#define MASKING_TONE 24.0
#define MASKING_NOISE 7.0
#define MASKING_FLAT 3.0
#define MASKING_PEAKED 7.0
#define MASKING_FEW 4.0
#define MASKING_ENOUGH 12.0
#define MASKING_STEP 10.7918
#define MASKING_FULL 100.0
#define MASKING_MIDDLE 5
#define MASKING_QUALITY 2.5

namespace sound {

	struct vorbis_masking {

		int32_t half = 0;
		int32_t bands = 0;
		int32_t starts [ MASKING_BANDS_MOST + 1 ] = { };
		double barks [ MASKING_BANDS_MOST ] = { };
		double quiet [ MASKING_BANDS_MOST ] = { };
		stock::list < double > spread;

	};

	double masking_quiet ( double hertz );

	void masking_prepare ( vorbis_masking& plan, int32_t half, int32_t rate );

	void masking_steps ( const vorbis_masking& plan, const float* spectrum, int32_t quality, double* out );

	double masking_at ( const vorbis_masking& plan, const double* steps, int32_t bin );

}