#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/formats/formats.h"
#include "gpu/handles/handles.h"
#include "graphics/canvas/canvas.h"

namespace graphics {

	struct snap_run {

		gpu::texture target;
		gpu::buffer back;
		gpu::format pixels = gpu::format::RGBA8_UNORM;
		int32_t width = 0;
		int32_t height = 0;
		uint64_t ticket = 0;
		bool pending = false;

	};

	bool snapping_fits ( gpu::format pixels );

	bool snapping_draw ( snap_run& run, canvas& paint, gpu::commands list );

	bool snapping_take ( snap_run& run, gpu::device on, stock::list < uint8_t >& pixels, bool wait = false );

	void snapping_drop ( snap_run& run, gpu::device on );

}