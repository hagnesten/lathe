#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp9/state/state.h"
#include "jobs/pool/pool.h"

#define VP9_SMOOTH_MOST 63

namespace films {

	struct vp9_smooth {

		uint16_t* at = nullptr;
		int64_t across = 0;
		int64_t along = 0;
		int32_t count = 0;
		int32_t reach = 0;
		int32_t level = 0;
		int32_t sharp = 0;
		int32_t depth = 8;

	};

	void vp9_smooth_levels ( vp9_decoder& of );

	void vp9_smooth_edge ( const vp9_smooth& by );

	void vp9_smooth_narrow ( uint16_t* at, int64_t across, bool rough, int32_t depth );

	void vp9_smooth_wide ( uint16_t* at, int64_t across, int32_t log );

	bool vp9_smooth_flat ( const uint16_t* at, int64_t across, int32_t first, int32_t last, int32_t limit );

	void vp9_smooth_square ( vp9_decoder& of, int32_t plane, int32_t pass, int32_t row, int32_t col );

	void vp9_smooth_frame ( vp9_decoder& of, jobs::pool& on );

}