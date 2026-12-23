#pragma once

#include "gpu/device/device.h"
#include "image/picture/picture.h"
#include "jobs/pool/pool.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define STILLS_SAMPLES_MOST 4096
#define STILLS_BOUNCES_MOST 32

namespace graphics {

	struct scene_view;

	struct still_shot {

		uint64_t camera = 0;
		int32_t width = 0;
		int32_t height = 0;
		image::picture light;
		gpu::texture shown;

	};

	struct still_order {

		int32_t samples = 64;
		int32_t bounces = 8;
		jobs::pool* crew = nullptr;
		stock::list < still_shot > shots;
		stock::list < stock::text > problems;

	};

	bool developing_trace ( still_order& order, const scene_view& view, const stock::text& root, still_shot& into );

	bool developing_take ( still_order& order, gpu::device on, gpu::commands list, const scene_view& view, const stock::text& root, int32_t width, int32_t height, gpu::texture& light );

	void developing_end ( still_order& order, gpu::device on );

}