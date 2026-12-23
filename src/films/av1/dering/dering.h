#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"
#include "jobs/pool/pool.h"

#define AV1_DERING_CELLS 16
#define AV1_DERING_SIDE 8

namespace films {

	struct av1_dering {

		int32_t plane = 0;
		int32_t row = 0;
		int32_t col = 0;
		int32_t first = 0;
		int32_t second = 0;
		int32_t damp = 0;
		int32_t way = 0;

	};

	void av1_dering_frame ( av1_decoder& of, const raw_picture& from, raw_picture& to, jobs::pool& on );

	void av1_dering_band ( const av1_decoder& of, const raw_picture& from, raw_picture& to, int32_t band );

	void av1_dering_square ( const av1_decoder& of, const raw_picture& from, raw_picture& to, int32_t row, int32_t col, int32_t which );

	int32_t av1_dering_way ( const raw_picture& from, int32_t row, int32_t col, int32_t& rough );

	int32_t av1_dering_pull ( int32_t gap, int32_t strength, int32_t shift );

	void av1_dering_run ( const av1_decoder& of, const raw_picture& from, raw_picture& to, const av1_dering& by );

}