#pragma once

#include "gpu/device/device.h"
#include "graphics/stills/paths/paths.h"
#include "image/picture/picture.h"
#include "jobs/pool/pool.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define STILLS_SAMPLES_MOST 4096
#define STILLS_BOUNCES_MOST 32

namespace graphics {

	struct scene_view;

	struct still_gathering;

	struct still_shot {

		uint64_t camera = 0;
		int32_t width = 0;
		int32_t height = 0;
		image::picture light;
		gpu::texture shown;
		still_gathering* gathering = nullptr;
		int32_t seen = 0;

	};

	struct still_order {

		int32_t samples = 64;
		int32_t bounces = 8;
		float finer = 1.0f;
		bool slowly = false;
		jobs::pool* crew = nullptr;
		stock::list < still_shot > shots;
		stock::list < stock::text > problems;

	};

	void developing_scene ( const still_order& order, const scene_view& view, const stock::text& root, const still_shot& shot, still_scene& scene, path_settings& how );

	void developing_problems ( still_order& order, const still_scene& scene );

	bool developing_begin ( still_order& order, const scene_view& view, const stock::text& root, still_shot& into );

	bool developing_show ( gpu::device on, gpu::commands list, still_shot& shot );

	int32_t developing_gathered ( const still_order& order );

	bool developing_done ( const still_order& order );

	void developing_copy ( const still_order& from, still_order& out );

	bool developing_trace ( still_order& order, const scene_view& view, const stock::text& root, still_shot& into );

	bool developing_take ( still_order& order, gpu::device on, gpu::commands list, const scene_view& view, const stock::text& root, int32_t width, int32_t height, gpu::texture& light );

	void developing_end ( still_order& order, gpu::device on );

}