#pragma once

#include "graphics/meshes/meshes.h"

namespace graphics {

	extern const char* const shadows_source;

	bool shadows_begin ( mesh_drawer& drawer, gpu::device on );

	float shadows_ring_reach ( const mesh_light& light, int32_t ring );

	float shadows_ring_depth ( const mesh_light& light, int32_t ring );

	void shadows_matrix ( const mesh_light& light, int32_t ring, float* out );

	bool shadows_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

	bool shadows_casters ( mesh_drawer& drawer, gpu::commands list, const float* matrix, const float* eye, float pixels_high, const double* origin, const solid_batch* standing, const mesh_item* items, int32_t count );

	gpu::bind_set shadows_material ( mesh_drawer& drawer, gpu::texture picture );

	void shadows_lamp_tiles ( mesh_light& light );

	void shadows_lamp_matrix ( const mesh_lamp& lamp, int32_t face, float* out );

	bool shadows_lamp_pass ( mesh_drawer& drawer, gpu::commands list, mesh_light& light, const solid_batch* standing, const mesh_item* items, int32_t count );

}