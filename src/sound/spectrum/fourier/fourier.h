#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define FOURIER_LEAST 8
#define FOURIER_MOST 1048576

namespace sound {

	struct fourier {

		int32_t size = 0;
		stock::list < int32_t > reverse;
		stock::list < float > turn_cos;
		stock::list < float > turn_sin;
		stock::list < float > split_cos;
		stock::list < float > split_sin;

	};

	bool fourier_prepare ( fourier& plan, int32_t size );

	int32_t fourier_bins ( const fourier& plan );

	void fourier_forward ( const fourier& plan, const float* block, float* real, float* imaginary );

	void fourier_back ( const fourier& plan, float* real, float* imaginary, float* block );

	void fourier_pass ( const fourier& plan, float* real, float* imaginary );

	void fourier_window ( int32_t size, stock::list < float >& out );

}