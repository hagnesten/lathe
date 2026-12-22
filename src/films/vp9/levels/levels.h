#pragma once
#include "stock/essentials/integers/integers.h"
#include "films/vp9/state/state.h"

namespace films {

	void vp9_levels_start ( vp9_decoder& of );

	const int16_t* vp9_levels_scan ( int32_t tx, int32_t type );

	int32_t vp9_level_size ( vp9_tile& tile, const uint8_t* spread, int32_t depth );

	int32_t vp9_levels_read ( vp9_decoder& of, vp9_tile& tile, int32_t plane, int32_t tx, int32_t type, int32_t context );

}