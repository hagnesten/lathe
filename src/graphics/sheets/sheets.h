#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/instances/instances.h"
#include "graphics/solids/solids.h"
#include "models/model/model.h"

#define SHEET_POINT_FLOATS 14

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_instance;

	struct mesh_part_look;

	struct mesh_sheet {

		stock::list < float > points;
		stock::list < uint32_t > corners;
		uint64_t key = 0;
		float low [ 3 ] = { };
		float high [ 3 ] = { };

	};

	struct sheet_place {

		uint64_t key = 0;
		gpu::buffer buffer;
		int64_t points = 0;
		int64_t corners = 0;

	};

	struct sheet_state {

		instance_memory memory;
		uint64_t frame = ~0ull;
		stock::list < sheet_place > placed;

	};

	void sheets_point ( mesh_sheet& into, const float* position, const float* normal, const float* uv );

	void sheets_seal ( mesh_sheet& of, bool leaning = true );

	const sheet_place* sheets_put ( mesh_drawer& drawer, const mesh_sheet& sheet );

	const models::model_part* sheets_part ( const mesh_drawer& drawer, const mesh_item& item, int32_t& slot );

	bool sheets_look ( mesh_drawer& drawer, const mesh_item& item, bool casters_only, mesh_instance& made, mesh_part_look& look );

	bool sheets_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only );

	bool sheets_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, int32_t count, bool casters_only );

	void sheets_end ( mesh_drawer& drawer );

}