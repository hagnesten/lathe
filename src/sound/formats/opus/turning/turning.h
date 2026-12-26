#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define OPUS_OVERLAP 120

namespace sound {

	struct opus_turning {

		int32_t half = 0;
		stock::list < float > cosines;
		stock::list < float > sines;
		stock::list < float > shift_cosines;
		stock::list < float > shift_sines;
		stock::list < float > work;

	};

	void opus_turning_open ( opus_turning& to, int32_t half );

	void opus_turning_circle ( opus_turning& of );

	void opus_turning_back ( opus_turning& of, const float* from, int32_t step, const float* slope, float* out );

}