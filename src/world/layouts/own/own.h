#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/entities/entities.h"

#define BESIDE_MOST 32

namespace world {

	struct own_parent {

		::world::entity entity;
		int32_t order = 0;
		int32_t spare = 0;

	};

	struct own_children {

		lathe::buffer < lathe::entity > list;

	};

	struct own_scene_entry {

		uint64_t id = 0;
		uint32_t scene = 0;
		int32_t order = 0;

	};

	struct own_scene_made {

		uint32_t scene = 0;

	};

	struct own_open_scene {

		uint64_t name = 0;
		uint32_t changes = 0;
		uint32_t spare = 0;

	};

	struct own_beside {

		uint64_t names [ BESIDE_MOST ] = { };
		int32_t placed [ BESIDE_MOST ] = { };
		int32_t pace [ BESIDE_MOST ] = { };
		uint32_t opened [ BESIDE_MOST ] = { };
		uint32_t changes = 0;
		uint32_t mirrored = 0;
		uint32_t regions = 0;
		uint32_t spare = 0;

	};

	struct own_net_part {

		uint32_t id = 0;
		uint32_t whole = 0;

	};

	struct own_pattern_member {

		uint64_t pattern = 0;
		uint64_t source = 0;
		uint64_t instance = 0;
		lathe::text overrides;

	};

	struct own_name {

		lathe::text value;

	};

	struct own_physics_state {

		lathe::buffer < uint8_t > contacts_3d;
		lathe::buffer < uint8_t > contacts_2d;
		lathe::buffer < uint8_t > joints_3d;
		lathe::buffer < uint8_t > joints_2d;
		lathe::buffer < uint8_t > zones_3d;
		lathe::buffer < uint8_t > zones_2d;
		lathe::buffer < uint8_t > ropes_3d;
		lathe::buffer < uint8_t > ropes_2d;
		lathe::buffer < uint8_t > cloths;
		lathe::buffer < uint8_t > liquids;
		lathe::buffer < uint8_t > frames_3d;
		lathe::buffer < uint8_t > frames_2d;

	};

}