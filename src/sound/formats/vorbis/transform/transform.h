#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

namespace sound {

	struct vorbis_transform {

		int32_t size = 0;
		stock::list < float > turn_cos;
		stock::list < float > turn_sin;
		stock::list < float > shift_cos;
		stock::list < float > shift_sin;
		stock::list < int32_t > reverse;
		stock::list < float > real;
		stock::list < float > imaginary;
		stock::list < float > folded;

	};

	bool transform_prepare ( vorbis_transform& out, int32_t size );

	void transform_fft ( const vorbis_transform& plan, float* real, float* imaginary );

	void transform_core ( vorbis_transform& plan, const float* in, float* out );

	void transform_forward ( vorbis_transform& plan, const float* block, float* spectrum );

	void transform_inverse ( vorbis_transform& plan, const float* spectrum, float* out );

	void transform_slope ( int32_t length, stock::list < float >& out );

	void transform_window ( float* block, int32_t size, const float* left, int32_t left_length, const float* right, int32_t right_length );

}