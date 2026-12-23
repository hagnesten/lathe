#pragma once

#include "gpu/frames/frames.h"
#include "models/model/model.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"

#define SHAPED_KEPT_FRAMES 120

namespace graphics {

	struct mesh_drawer;

	struct shaped_mesh {

		stock::name key;
		uint64_t version = 0;
		const float* points = nullptr;
		const float* normals = nullptr;
		const float* across = nullptr;
		const uint32_t* corners = nullptr;
		int32_t point_count = 0;
		int32_t corner_count = 0;
		float metal = 0.0f;
		float rough = 0.5f;
		bool smooth = true;

	};

	bool shaped_check ( const shaped_mesh& from, stock::text& why );

	bool shaped_model ( const shaped_mesh& from, models::model& out, stock::text& why );

	int32_t shaped_slot ( mesh_drawer& drawer, stock::name key );

	void shaped_take ( mesh_drawer& drawer, const shaped_mesh& from );

	void shaped_let_go ( mesh_drawer& drawer );

}