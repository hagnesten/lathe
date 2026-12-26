#pragma once

#include "graphics/meshes/meshes.h"

namespace graphics {

	int32_t modeling_file ( mesh_drawer& drawer, stock::name path, bool passing = false );

	void modeling_follow ( mesh_drawer& drawer );

	void modeling_fill ( mesh_drawer& drawer, mesh_model_slot& made );

	void modeling_make ( mesh_drawer& drawer, mesh_model_slot& made );

	void modeling_flesh ( mesh_drawer& drawer, mesh_model_slot& made );

	void modeling_drop ( mesh_drawer& drawer, mesh_model_slot& one );

	int32_t modeling_spare ( const mesh_drawer& drawer );

	int32_t modeling_reload ( mesh_drawer& drawer, const stock::text& path );

	int32_t modeling_find ( const mesh_drawer& drawer, stock::name path );

	bool modeling_upload ( mesh_drawer& drawer, gpu::commands list );

	bool modeling_here ( const mesh_drawer& drawer, const mesh_item& item, bool casters_only, int32_t blend, int32_t& slot );

	gpu::texture modeling_picture ( const mesh_model_slot& file, int32_t index, gpu::texture fallback );

	void modeling_pose ( const mesh_model_slot& file, const mesh_item& item, stock::list < stock::matrix4 >& deltas );

	const models::model_clip* modeling_clip ( const mesh_model_slot& file, const mesh_item& item, float& time );

	void modeling_weights ( const mesh_model_slot& file, const mesh_item& item, stock::list < float >& out );

}