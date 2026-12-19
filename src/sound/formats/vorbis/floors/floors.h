#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/vorbis/bits/bits.h"
#include "sound/formats/vorbis/setup/setup.h"

#define FLOORS_DB_STEP 0.546875
#define FLOORS_DB_TO_LINEAR 0.11512925464970228

namespace sound {

	struct vorbis_floor_data {

		bool used = false;
		int32_t ys [ SETUP_FLOOR1_VALUES_MOST ] = { };
		int32_t amplitude = 0;
		stock::list < float > coefficients;

	};

	bool floors_decode ( const vorbis_setup& setup, const vorbis_floor& floor, vorbis_bits& from, vorbis_floor_data& out );

	void floors_curve ( const vorbis_floor& floor, const vorbis_floor_data& data, int32_t half, float* out );

	void floors_curve_one ( const vorbis_floor& floor, const vorbis_floor_data& data, int32_t half, float* out );

	void floors_curve_zero ( const vorbis_floor& floor, const vorbis_floor_data& data, int32_t half, float* out );

	int32_t floors_point ( int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t x );

	void floors_line ( int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t half, float* out );

	float floors_db ( int32_t value );

	double floors_bark ( double x );

}