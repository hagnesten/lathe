#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/instances/instances.h"
#include "graphics/splats/stowing/stowing.h"

#define LAYING_QUADS 16384
#define LAYING_SOLID 0
#define LAYING_VEIL 1
#define LAYING_PLAIN 2
#define LAYING_GAMMA 2.2f
#define LAYING_WIDE 1.4f

namespace graphics {

	struct mesh_drawer;

	struct splat_far {

		const splat_item* item = nullptr;
		splat_file* file = nullptr;
		float far = 0.0f;

	};

	extern const char* const laying_source;

	bool laying_ready ( mesh_drawer& drawer );

	void laying_prepare ( mesh_drawer& drawer );

	bool laying_begin ( mesh_drawer& drawer );

	void laying_end ( mesh_drawer& drawer );

	bool laying_corners ( mesh_drawer& drawer, gpu::commands list );

	void laying_instance ( const splat_item& item, const splat_file& file, const float* eye, float width, float height, mesh_instance& out );

	bool laying_inverse ( const float* model, float* out );

	bool laying_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const splat_item& item, splat_file& file, int32_t look, float width, float height );

	bool laying_points ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps );

	bool laying_splats ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps );

	float laying_far ( const splat_item& item, const splat_file& file, const float* eye );

	bool laying_before ( const splat_far& a, const splat_far& b );

}