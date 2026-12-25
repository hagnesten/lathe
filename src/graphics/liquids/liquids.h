#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "graphics/sampling/sampling.h"

#define LIQUIDS_MARGIN 1.001f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	struct mesh_instance;

	struct paint_program;

	extern const char* const liquids_plain_source;

	extern const char* const liquids_source;

	enum class liquid_faces : uint8_t {

		ALL,
		FRONTS,
		BACKS

	};

	struct liquid_pipeline {

		const sampled_pipeline* plain = nullptr;
		liquid_faces faces = liquid_faces::ALL;
		sampled_pipeline own;

	};

	struct liquid_look {

		int32_t paint = -1;
		uint64_t version = 0;
		gpu::shader pixel;
		gpu::shader met;
		bool traced = false;
		stock::list < liquid_pipeline > pipelines;

	};

	void liquids_fill ( const mesh_item& from, const float* low, const float* high, mesh_instance& into );

	float liquids_reach ( const mesh_drawer& drawer, const mesh_item& of );

	int32_t liquids_key ( int32_t paint );

	liquid_look& liquids_look ( mesh_drawer& drawer, int32_t paint );

	void liquids_shaders ( mesh_drawer& drawer, const paint_program& from, liquid_look& into );

	void liquids_put ( mesh_drawer& drawer, liquid_look& made );

	sampled_pipeline& liquids_pipeline ( liquid_look& from, gpu::bind_layout layout, const sampled_pipeline& plain, liquid_faces faces );

	gpu::pipeline liquids_take ( mesh_drawer& drawer, int32_t paint, sampled_pipeline& plain, liquid_faces faces );

	bool liquids_use ( mesh_drawer& drawer, gpu::commands list, int32_t paint, sampled_pipeline& plain, liquid_faces faces );

	void liquids_drop ( mesh_drawer& drawer, liquid_look& from );

	void liquids_end ( mesh_drawer& drawer );

}