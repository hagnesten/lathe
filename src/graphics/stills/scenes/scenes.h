#pragma once

#include "graphics/batches/batches.h"
#include "graphics/meshes/meshes.h"
#include "graphics/solids/solids.h"
#include "graphics/stills/rays/rays.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"

namespace graphics {

	struct still_surface {

		stock::vector3 color = { 1.0f, 1.0f, 1.0f };
		stock::vector3 glow;
		float metal = 0.0f;
		float rough = 0.5f;
		uint32_t layers = 1;
		bool casts = true;

	};

	struct still_scene {

		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > normals;
		stock::list < ray_triangle > triangles;
		stock::list < still_surface > surfaces;
		ray_tree tree;
		solid_set solids;
		mesh_light light;
		stock::matrix4 lens;
		stock::vector3 clear;

	};

	void scenes_begin ( still_scene& scene, const mesh_light& light, const float* view_projection );

	void scenes_solid ( still_scene& scene, solid shape, const stock::matrix4& place, const still_surface& surface );

	void scenes_item ( still_scene& scene, const mesh_item& item );

	void scenes_batch ( still_scene& scene, const solid_batch& batch );

	bool scenes_end ( still_scene& scene );

}