#pragma once

#include "stock/essentials/integers/integers.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/drawing/drawing.h"
#include "graphics/paints/paints.h"

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_light;

	struct solid_batch;

	extern const char* const holes_source;

	struct hole_state {

		float time = 0.0f;
		float quality = 0.0f;

	};

	void holes_begin ( mesh_drawer& drawer, const mesh_light& light );

	int32_t holes_paint ( const mesh_drawer& drawer, stock::name material );

	gpu::pipeline holes_take ( mesh_drawer& drawer, int32_t paint, hole_kind kind );

	bool holes_use ( mesh_drawer& drawer, gpu::commands list, stock::name material, hole_kind kind );

	uint64_t holes_key ( const mesh_drawer& drawer, stock::name material );

	uint64_t holes_item_key ( const mesh_drawer& drawer, const mesh_item& item );

	uint64_t holes_batch_key ( const mesh_drawer& drawer, const solid_batch& of );

}