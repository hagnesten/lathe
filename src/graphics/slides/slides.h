#pragma once

#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "stock/essentials/integers/integers.h"

namespace graphics {

	struct mesh_drawer;

	extern const char* const slides_shader_source;

	struct slide_drawer {

		gpu::shader vertex;
		gpu::shader fill;
		gpu::shader shrink;
		gpu::pipeline fill_pipeline;
		gpu::pipeline shrink_pipeline;
		gpu::bind_layout layouts [ 4 ];
		int32_t picture = 0;
		int32_t filter = 0;
		bool tried = false;

	};

	bool slides_begin ( mesh_drawer& drawer );

	gpu::pipeline slides_pipeline ( const mesh_drawer& drawer, gpu::shader pixel );

	bool slides_pass ( mesh_drawer& drawer, gpu::commands list, gpu::view from, gpu::pipeline by, int32_t layer, int32_t level );

	bool slides_paint ( mesh_drawer& drawer, gpu::commands list, gpu::texture from, int32_t layer );

	bool slides_run ( mesh_drawer& drawer, gpu::commands list );

	void slides_end ( mesh_drawer& drawer );

}