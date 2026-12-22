#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "gpu/resources/resources.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/device/device.h"
#include "graphics/sampling/sampling.h"

#define RELIEFS_SETS_MOST 1024
#define RELIEFS_PICTURES 5
#define RELIEFS_SHADOW_PICTURES 2
#define RELIEFS_THICK_LEAST 0.01f
#define RELIEFS_CUT_LEAST 0.004f

namespace graphics {

	struct mesh_drawer;

	struct mesh_item;

	extern const char* const relief_card_source;

	extern const char* const relief_shadow_source;

	struct relief_set {

		uint32_t layout = 0;
		uint32_t filter = 0;
		uint32_t pictures [ RELIEFS_PICTURES ] = { };
		gpu::bind_set set;

	};

	struct relief_state {

		gpu::format color = gpu::format::UNDEFINED;
		gpu::format depth = gpu::format::UNDEFINED;
		bool ready = false;
		bool failed = false;
		gpu::shader vertex;
		gpu::shader card_pixel;
		gpu::shader deep_pixel;
		gpu::shader shadow_vertex;
		gpu::shader shadow_pixel;
		gpu::bind_layout shadow_layouts [ 4 ];
		sampled_pipeline card;
		sampled_pipeline deep;
		gpu::pipeline shadow;
		gpu::sampler crisp;
		gpu::sampler smooth;
		int32_t shadow_bindings [ RELIEFS_SHADOW_PICTURES ] = { };
		int32_t shadow_filter_binding = 0;
		stock::list < relief_set > sets;
		stock::list < int32_t > picked;

	};

	bool reliefs_item ( const mesh_item& item );

	bool reliefs_deep ( const mesh_drawer& drawer, const mesh_item& item );

	bool reliefs_ready ( mesh_drawer& drawer );

	bool reliefs_cards_begin ( mesh_drawer& drawer );

	bool reliefs_shadows_begin ( mesh_drawer& drawer );

	void reliefs_streams ( gpu::pipeline_desc& desc );

	void reliefs_end ( mesh_drawer& drawer );

	gpu::bind_set reliefs_set ( mesh_drawer& drawer, gpu::bind_layout layout, const int32_t* bindings, const gpu::texture* pictures, int32_t count, int32_t filter_binding, gpu::sampler filter, gpu::buffer values );

	bool reliefs_pick ( mesh_drawer& drawer, const mesh_item* items, int32_t count, bool casters_only );

	bool reliefs_draw ( mesh_drawer& drawer, gpu::commands list, const float* constants, gpu::bind_set lamps, const mesh_item* items, int32_t count );

	bool reliefs_shadow ( mesh_drawer& drawer, gpu::commands list, const float* constants, const mesh_item* items, int32_t count );

}