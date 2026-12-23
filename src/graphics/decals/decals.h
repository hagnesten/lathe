#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "graphics/sampling/sampling.h"

#define DECALS_TURN 75.0f
#define DECALS_SOFT 0.2f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_instance;

	extern const char* const decals_source;

	struct decal_item {

		stock::name picture;
		stock::name material;
		float model [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float own [ 4 ] = { };
		float metal = 0.0f;
		float rough = 0.8f;
		float turn = DECALS_TURN;
		float soft = DECALS_SOFT;
		uint32_t layers = 1;
		int32_t order = 0;

	};

	struct decal_look {

		int32_t paint = -1;
		uint64_t version = 0;
		gpu::shader pixel;
		sampled_pipeline own;

	};

	gpu::bind_set decals_pictures ( mesh_drawer& drawer, const decal_item& of );

	decal_look& decals_look ( mesh_drawer& drawer, int32_t paint );

	void decals_instance ( const decal_item& from, mesh_instance& into );

	bool decals_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const stock::list < decal_item >& decals );

	void decals_drop ( mesh_drawer& drawer, decal_look& from );

	void decals_end ( mesh_drawer& drawer );

}