#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/drawing/drawing.h"
#include "gpu/resources/resources.h"

namespace graphics {

	struct mesh_item;

	struct mark_picture {

		gpu::texture numbers;
		gpu::texture deep;
		int32_t width = 0;
		int32_t height = 0;

	};

	int32_t marking_last ( stock::list < mesh_item >& items, int32_t count );

	bool marking_make ( gpu::device on, int32_t width, int32_t height, mark_picture& out );

	void marking_drop ( gpu::device on, mark_picture& which );

	bool marking_begin ( gpu::commands list, gpu::device on, const mark_picture& into );

}