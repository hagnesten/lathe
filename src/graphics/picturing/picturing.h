#pragma once

#include "graphics/meshes/meshes.h"

namespace graphics {

	int32_t picturing_file ( mesh_drawer& drawer, stock::name path, bool shown = true, models::material_packing how = models::material_packing::PLAIN, bool fixed = true );

	bool picturing_used ( const mesh_drawer& drawer, stock::name path );

	bool picturing_live_wanted ( const mesh_drawer& drawer, stock::name path, uint64_t version );

	void picturing_live ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, const stock::list < stock::list < uint8_t > >& levels, uint64_t version );

	void picturing_live_pieces ( mesh_drawer& drawer, stock::name path, int32_t width, int32_t height, int32_t levels, const stock::list < live_piece >& pieces, uint64_t version );

	bool picturing_live_texture ( mesh_drawer& drawer, mesh_picture_slot& one );

	bool picturing_live_upload ( mesh_drawer& drawer, gpu::commands list, mesh_picture_slot& one );

	gpu::texture picturing_found ( const mesh_drawer& drawer, stock::name path, bool shown = true );

	bool picturing_upload ( mesh_drawer& drawer, gpu::commands list );

	gpu::texture picturing_make ( mesh_drawer& drawer, gpu::commands list, const models::model_image& image, bool shown, models::material_packing how, stock::text& packing, int32_t fewer, image::picture* ready = nullptr, float cut = 0.0f );

	gpu::texture picturing_plain ( mesh_drawer& drawer, gpu::commands list, const image::picture& plain, int32_t fewer = 0, float cut = 0.0f );

	gpu::texture picturing_packed ( mesh_drawer& drawer, gpu::commands list, const packed_picture& packed, int32_t fewer );

	gpu::texture picturing_send ( mesh_drawer& drawer, gpu::commands list, gpu::format pixels, int32_t width, int32_t height, const stock::list < const uint8_t* >& levels, int32_t fewer );

	void picturing_drop ( mesh_drawer& drawer, gpu::texture& which );

	void picturing_take ( mesh_drawer& drawer, gpu::commands list, stock::text& packing, gpu::texture& texture, int32_t fewer );

	void picturing_packs_take ( mesh_drawer& drawer, gpu::commands list );

	void picturing_slant ( mesh_drawer& drawer, int32_t most );

	gpu::sampler picturing_filter ( const mesh_drawer& drawer, stock::name picture, bool clamps, bool casters_only );

	void picturing_fewer ( mesh_drawer& drawer, const int32_t* fewer );

	int32_t picturing_fewer_levels ( int32_t width, int32_t height, int32_t levels, int32_t fewer );

}