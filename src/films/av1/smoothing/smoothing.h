#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/av1/state/state.h"
#include "jobs/pool/pool.h"

#define AV1_SMOOTH_BAND 32
#define AV1_SMOOTH_TOP 63
#define AV1_SMOOTH_ROOM 14

namespace films {

	struct av1_edge {

		uint16_t* at = nullptr;
		int64_t across = 0;
		int64_t along = 0;
		int32_t taps = 0;
		int32_t limit = 0;
		int32_t step = 0;
		int32_t rough = 0;
		int32_t flat = 0;
		int32_t depth = 8;

	};

	void av1_smooth_frame ( av1_decoder& of, jobs::pool& on );

	void av1_smooth_band ( av1_decoder& of, int32_t plane, int32_t pass, int32_t band );

	void av1_smooth_cell ( av1_decoder& of, int32_t plane, int32_t pass, int32_t row, int32_t col );

	int32_t av1_smooth_level ( const av1_decoder& of, const av1_block& block, int32_t which );

	void av1_smooth_edge ( const av1_edge& by );

	void av1_smooth_narrow ( uint16_t* at, int64_t across, bool rough, int32_t depth );

	void av1_smooth_wide ( uint16_t* at, int64_t across, int32_t reach );

}