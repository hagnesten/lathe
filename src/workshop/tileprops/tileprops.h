#pragma once

#include "stock/essentials/integers/integers.h"
#include "maps/map/map.h"
#include "workshop/filling/filling.h"
#include "workshop/levels/levels.h"

#define TILEPROPS_RATE 100.0
#define TILEPROPS_LAST 1048576

namespace workshop {

	bool tileprops_picture ( const levels_run& run, const maps::map_tile_picture& shown, stock::text& out );

	void tileprops_parallax ( const levels_run& run, const maps::map_layer& layer, double x, double y, entity_filler& made );

	uint64_t tileprops_clip ( levels_run& run, int32_t set, uint32_t gid );

	void tileprops_moves ( levels_run& run, int32_t set, uint32_t gid, entity_filler& made );

	bool tileprops_box ( const maps::map_object& shape );

	bool tileprops_shape ( const levels_run& run, const maps::map_object& shape, const maps::map_tile_picture& shown, bool across, bool down, entity_filler& made );

	bool tileprops_shapes ( levels_run& run, int32_t set, uint32_t gid, bool across, bool down, entity_filler& made );

}