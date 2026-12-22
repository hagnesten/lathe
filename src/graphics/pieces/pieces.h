#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/device/device.h"
#include "gpu/handles/handles.h"

#define PIECES_TEXEL 4

namespace graphics {

	struct live_piece {

		int32_t x = 0;
		int32_t y = 0;
		int32_t width = 0;
		int32_t height = 0;
		stock::list < stock::list < uint8_t > > levels;

	};

	bool pieces_upload ( gpu::device on, gpu::commands list, gpu::texture to, int32_t width, int32_t height, int32_t levels, const live_piece& one );

}