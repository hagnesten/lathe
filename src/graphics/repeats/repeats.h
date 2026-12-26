#pragma once

#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/batches/batches.h"
#include "graphics/details/details.h"
#include "graphics/instances/instances.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;
	struct mesh_model_slot;

	struct repeat_draw {

		int32_t item = 0;
		int32_t slot = 0;
		int32_t part = 0;
		int32_t paint = -1;
		int32_t thin = -1;
		gpu::buffer points;
		int64_t points_at = 0;
		uint64_t shifted = 0;
		gpu::bind_set look;
		int32_t first_index = 0;
		int32_t index_count = 0;
		int32_t group = 0;
		bool painted = false;
		bool lamps = false;
		bool fronts = false;
		bool pours = false;
		bool whole = false;
		bool blows = false;
		bool left = false;
		mesh_instance made;

	};

	struct repeat_group {

		int32_t first = 0;
		int32_t count = 0;
		int32_t start = 0;
		int32_t filled = 0;

	};

	struct repeat_state {

		stock::list < repeat_draw > draws;
		stock::list < repeat_group > groups;
		stock::list < int32_t > places;
		stock::list < stock::matrix4 > deltas;
		solid_cut cut;
		int32_t hidden = 0;
		bool all = false;

	};

	float repeats_reach ( const float* low, const float* high, const float* model, float* middle );

	bool repeats_out_of_view ( const mesh_drawer& drawer, const mesh_model_slot& file, const mesh_item& item );

	bool repeats_alike ( const repeat_draw& a, const repeat_draw& b, const mesh_item* items );

	void repeats_group ( repeat_state& state, const mesh_item* items );

	bool repeats_gather ( mesh_drawer& drawer, const mesh_item* items, int32_t at, int32_t slot, bool casters_only );

	bool repeats_draw ( mesh_drawer& drawer, gpu::commands list, const mesh_item* items, bool casters_only );

}