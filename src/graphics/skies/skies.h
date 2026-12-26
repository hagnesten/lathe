#pragma once

#include "graphics/meshes/meshes.h"

namespace graphics {

	extern const char* const skies_head_source;

	extern const char* const skies_source;

	bool skies_begin ( mesh_drawer& drawer, gpu::device on, gpu::format color, gpu::format depth );

	void skies_data ( const mesh_light& light, const float* view_projection, const float* eye, float* out );

	bool skies_ready ( const mesh_drawer& drawer, const mesh_light& light );

	bool skies_air ( mesh_drawer& drawer, gpu::commands list, const mesh_light& light );

	gpu::texture skies_beneath ( const mesh_drawer& drawer );

	gpu::texture skies_texture ( const mesh_drawer& drawer );

	gpu::bind_set skies_set ( mesh_drawer& drawer );

	void skies_basis ( const float* d, float* out );

	void skies_harmonics ( const image::picture& panorama, float* out );

	void skies_drop ( mesh_drawer& drawer );

	bool skies_upload ( gpu::commands list, gpu::texture into, int32_t level, const image::picture& from, int32_t layer = 0 );

	bool skies_read ( const mesh_drawer& drawer, stock::name path, const char* what, image::picture& out, stock::text& problem );

	bool skies_load ( mesh_drawer& drawer, gpu::commands list, stock::name path );

}