#pragma once

#include "graphics/meshes/meshes.h"

#define SHADOWS_LEAST 0.5f

namespace graphics {

	extern const char* const shadows_source;

	struct shadow_tile {

		gpu::texture color;
		gpu::texture depth;
		float clear = 0.0f;
		int32_t left = 0;
		int32_t top = 0;
		int32_t size = 0;
		uint32_t casters = MESH_LAYERS_ALL;
		uint64_t key = 0;
		uint64_t still = 0;
		int32_t movers = 0;
		const stay_layer* layer = nullptr;
		const ground_state* ground = nullptr;
		float texel = 0.0f;
		float least = 0.0f;
		const char* name = "";

	};

	bool shadows_begin ( mesh_drawer& drawer, gpu::device on );

	bool shadows_resize ( mesh_drawer& drawer, int32_t ring_size, int32_t rings );

	int32_t shadows_across ( int32_t rings );

	int32_t shadows_down ( int32_t rings );

	float shadows_ring_reach ( const mesh_light& light, int32_t ring );

	float shadows_ring_depth ( const mesh_light& light, int32_t ring );

	float shadows_ring_span ( const mesh_light& light, int32_t ring );

	uint64_t shadows_matrix ( const mesh_light& light, int32_t ring, float* out );

	uint64_t shadows_look_key ( const mesh_item& item );

	gpu::pass_desc shadows_target ( const mesh_drawer& drawer, const shadow_tile& tile, bool loads );

	bool shadows_tile ( mesh_drawer& drawer, gpu::commands list, const shadow_tile& tile, const float* matrix, const float* eye, const double* origin, uint32_t sees, const solid_batch* standing, const mesh_item* items, int32_t count, shadow_kept& held );

	bool shadows_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool shadows_flakes ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, int32_t size, const mesh_item* items, int32_t count );

	bool shadows_casters ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, uint32_t casters, const double* origin, uint32_t sees, const solid_batch* standing, const ground_part* part, const mesh_item* items, int32_t count );

	gpu::bind_set shadows_material ( mesh_drawer& drawer, gpu::texture picture, gpu::buffer values, gpu::sampler filter );

	uint64_t shadows_lamp_key ( const mesh_light& light, const mesh_lamp& lamp, int32_t face );

	void shadows_lamp_matrix ( const mesh_lamp& lamp, int32_t face, float* out );

}