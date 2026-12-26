#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/device/device.h"
#include "gpu/resources/resources.h"

#define STAYS_SETTLED 8
#define STAYS_BAND 0.1

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;
	struct mesh_light;
	struct shadow_kept;
	struct shadow_tile;
	struct solid_batch;
	struct solid_cut;

	enum class stay_part : int32_t {

		WHOLE,
		STILL,
		MOVING

	};

	struct stay_row {

		uint64_t key = 0;
		int64_t since = 0;

	};

	struct stay_rows {

		stock::list < stay_row > rows;
		int32_t count = 0;

	};

	struct stay_caster {

		float middle [ 3 ] = { };
		float radius = 0.0f;
		float sway = 0.0f;
		uint32_t layers = 0;
		uint64_t key = 0;
		bool settled = false;
		bool moves = false;
		bool small = false;

	};

	struct stay_layer {

		gpu::buffer data;
		int32_t side = 0;
		int32_t high = 0;
		int32_t refused = 0;

	};

	struct stay_sum {

		uint64_t still = 0;
		uint64_t moving = 0;
		int32_t movers = 0;

	};

	struct stay_state {

		stay_rows last;
		stay_rows now;
		int64_t turn = -1;
		stock::list < stay_caster > casters;
		stay_layer rings;
		stay_layer lamps;
		stay_part part = stay_part::WHOLE;
		bool mixed = false;
		int64_t told [ 2 ] = { };

	};

	void stays_end ( mesh_drawer& drawer );

	int64_t stays_since ( const stay_rows& in, uint64_t key );

	void stays_put ( stay_rows& in, uint64_t key, int64_t since );

	void stays_turn ( mesh_drawer& drawer );

	uint64_t stays_place ( const mesh_drawer& drawer, const double* place, uint64_t look, int64_t& since );

	void stays_casters ( mesh_drawer& drawer, const mesh_light& light, mesh_item* items, int32_t count, const solid_batch* standing );

	stay_sum stays_sort ( mesh_drawer& drawer, const solid_cut& cut, uint32_t casters, float texel, float least );

	bool stays_casts ( const mesh_drawer& drawer, const mesh_item& item );

	bool stays_ready ( mesh_drawer& drawer, stay_layer& layer, int32_t side, int32_t high );

	bool stays_copy ( gpu::commands list, const shadow_tile& tile, bool back );

	bool stays_wanted ( const shadow_tile& tile, const shadow_kept& held );

}