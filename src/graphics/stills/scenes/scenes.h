#pragma once

#include "graphics/stills/looks/looks.h"

namespace graphics {

	struct still_vertex {

		stock::vector3 position;
		stock::vector3 normal;
		stock::vector2 uv;
		stock::vector4 tangent;
		stock::vector4 tint = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	void scenes_begin ( still_scene& scene, const mesh_light& light, const float* view_projection );

	void scenes_vertex ( still_scene& scene, const stock::matrix4& place, const stock::matrix3& facing, const still_vertex& from );

	void scenes_solid ( still_scene& scene, solid shape, const stock::matrix4& place, const still_surface& surface );

	const still_model& scenes_model ( still_scene& scene, stock::name path );

	void scenes_pose ( const models::model& data, const mesh_item& item, stock::list < stock::matrix4 >& deltas );

	int32_t scenes_image ( still_scene& scene, const still_model& model, int32_t image );

	bool scenes_part_look ( still_scene& scene, const still_model& model, const models::model_part& part, const mesh_item& item, still_surface& surface );

	void scenes_file ( still_scene& scene, const mesh_item& item, const still_surface& surface );

	void scenes_item ( still_scene& scene, const mesh_item& item );

	void scenes_batch ( still_scene& scene, const solid_batch& batch );

	bool scenes_end ( still_scene& scene );

}