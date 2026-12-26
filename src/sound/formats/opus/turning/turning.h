#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define OPUS_OVERLAP 120
#define OPUS_TURNING_MOST 960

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

	void opus_turning_flat ( opus_turning& of, const float* from, int32_t step, float* flat );

	float opus_turning_weight ( int32_t half, int32_t i, const float* slope, int32_t& at );

	void opus_turning_back ( opus_turning& of, const float* from, int32_t step, const float* slope, float* out );

	void opus_turning_forth ( opus_turning& of, const float* from, int32_t step, const float* slope, float* out );

}