#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/eclipsing/steps/steps.h"

#define PYRAMID_TILE 4
#define PYRAMID_LEVELS_MOST 13
#define PYRAMID_GROUP 8
#define PYRAMID_KNOBS 32

namespace graphics {

	struct pyramid_state {

		eclipse_step first [ 2 ];
		eclipse_step half;

	};

	struct pyramid_picture {

		gpu::buffer cells;
		int64_t room = 0;
		int32_t width = 0;
		int32_t height = 0;
		int32_t levels = 0;
		int32_t wide [ PYRAMID_LEVELS_MOST ] = { };
		int32_t tall [ PYRAMID_LEVELS_MOST ] = { };
		int32_t from [ PYRAMID_LEVELS_MOST ] = { };
		int32_t total = 0;

	};

	bool pyramids_begin ( pyramid_state& state, gpu::device on, stock::text& problem );

	void pyramids_end ( pyramid_state& state );

	void pyramids_lay ( pyramid_picture& of, int32_t width, int32_t height );

	void pyramids_drop ( gpu::device on, pyramid_picture& of );

	bool pyramids_build ( pyramid_state& state, gpu::commands list, gpu::texture depth, int32_t width, int32_t height, int32_t samples, pyramid_picture& into );

}