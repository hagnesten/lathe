#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "maps/map/map.h"
#include "workshop/actions/actions.h"
#include "workshop/gridding/gridding.h"

#define LEVELS_DEPTH_STEP 0.01
#define LEVELS_NOTES_MOST 4
#define LEVELS_SPRITES_MOST 4096
#define LEVELS_UNTURNED "tiles turned by a sixth on hexagons are laid unturned"

namespace workshop {

	struct levels_clip {

		uint32_t gid = 0;
		uint64_t id = 0;

	};

	struct levels_run {

		action_context* at = nullptr;
		const maps::map_document* document = nullptr;
		stock::text root;
		stock::text path;
		double pixels = 16.0;
		stock::list < uint64_t > ids;
		stock::list < levels_clip > clips;
		uint64_t top = 0;
		int32_t tile_maps = 0;
		int32_t objects = 0;
		int32_t pictures = 0;
		int32_t sprites = 0;
		int32_t skipped = 0;
		int32_t unapplied = 0;
		stock::list < stock::text > notes;

	};

	void levels_register ( action_registry& registry );

	void levels_note ( levels_run& run, const stock::text& note );

	bool levels_picture ( levels_run& run, const maps::map_tileset& set, stock::text& out );

	bool levels_rules ( levels_run& run, const maps::map_tileset& set, const gridding_layout& laid, double aside, stock::text& out );

	bool levels_value ( const world::world& in, int32_t type, const char* field, const maps::map_property& given, stock::text& out );

	bool levels_properties ( levels_run& run, uint64_t id, const stock::list < maps::map_property >& given );

	stock::text levels_lines ( const stock::list < maps::map_property >& given, const stock::text& words );

	bool levels_tiles ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order );

	bool levels_props ( levels_run& run, const maps::map_layer& layer, int32_t set, uint64_t holder, double z, int32_t& order );

	bool levels_prop ( levels_run& run, const maps::map_layer& layer, int32_t cell, int32_t set, const maps::map_tile_picture& shown, const stock::text& picture, uint64_t holder, int32_t order );

	bool levels_ints ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order );

	bool levels_image ( levels_run& run, const maps::map_layer& layer, uint64_t holder, double z, int32_t& order );

	bool levels_object ( levels_run& run, const maps::map_object& given, uint64_t holder, int32_t order );

	bool levels_layer ( levels_run& run, int32_t index, uint64_t holder, double z, int32_t& order );

	bool levels_create ( action_context& at, const action_values& given, action_result& out );

}