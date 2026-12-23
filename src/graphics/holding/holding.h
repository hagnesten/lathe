#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/resolving/resolving.h"
#include "graphics/texels/texels.h"

namespace graphics {

	struct held_marks {

		gpu::texture picture;
		gpu::texture drawn;
		gpu::bind_set drawn_set;
		bool shown = false;

	};

	struct held_view {

		gpu::texture depth;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 1;
		const float* view_projection = nullptr;
		const float* eye = nullptr;

	};

	bool holding_make ( resolving_drawer& resolving, const held_view& of, held_marks& out );

	void holding_drop ( gpu::device on, const held_marks& which );

	bool holding_draw ( texel_state& state, mesh_drawer& drawer, resolving_drawer& resolving, gpu::commands list, const held_view& of, const stock::list < mesh_item >& items, const stock::list < texel_look >& looks, held_marks& into );

}