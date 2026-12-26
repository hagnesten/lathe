#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/device/device.h"
#include "gpu/drawing/drawing.h"
#include "gpu/resources/resources.h"
#include "graphics/details/details.h"
#include "models/model/model.h"

#define TRIMS_A_FRAME 2
#define TRIMS_CALM 60
#define TRIMS_SPARE 1

namespace graphics {

	struct mesh_drawer;
	struct mesh_item;
	struct mesh_model_slot;

	struct trim_file {

		stock::list < float > points;
		stock::list < uint32_t > indices;
		stock::list < models::model_part > parts;
		int64_t bytes = 0;
		int64_t whole = 0;
		int32_t cut = 0;
		int32_t wants = 0;
		int32_t picked = MODEL_LEVELS_MOST;
		int32_t calm = 0;
		bool kept = false;
		bool late = false;

	};

	struct trim_cut {

		stock::list < float > points;
		stock::list < uint32_t > indices;
		stock::list < models::model_part > parts;

	};

	bool trims_fits ( const models::model& data );

	void trims_keep ( const mesh_drawer& drawer, mesh_model_slot& one, stock::list < float >& points );

	void trims_again ( mesh_drawer& drawer );

	void trims_begin ( mesh_drawer& drawer );

	void trims_note ( mesh_drawer& drawer, int32_t slot, int32_t level );

	bool trims_plain ( const mesh_drawer& drawer, const mesh_item& item );

	float trims_allowed ( const detail_view& view, const float* eye, const float* model, const float* low, const float* high );

	void trims_view ( mesh_drawer& drawer, const detail_view& view, const float* eye, const mesh_item* items, int32_t count );

	void trims_make ( const trim_file& from, int32_t cut, trim_cut& out );

	bool trims_send ( mesh_drawer& drawer, gpu::commands list, mesh_model_slot& one, int32_t cut );

	bool trims_run ( mesh_drawer& drawer, gpu::commands list );

}