#pragma once

#include "graphics/batches/batches.h"
#include "graphics/meshes/meshes.h"
#include "graphics/solids/solids.h"
#include "stock/math/rays/rays.h"
#include "image/picture/picture.h"
#include "models/materials/materials.h"
#include "models/model/model.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"

#define STILL_PICTURE_COLOR 0
#define STILL_PICTURE_BUMPS 1
#define STILL_PICTURE_FINISH 2
#define STILL_PICTURE_GLOW 3
#define STILL_PICTURES 4

namespace graphics {

	struct still_surface {

		stock::vector3 color = { 1.0f, 1.0f, 1.0f };
		stock::vector3 glow;
		float metal = 0.0f;
		float rough = 0.5f;
		float open = 1.0f;
		float cutout = 0.0f;
		float bump_scale = 1.0f;
		float glass = 0.0f;
		float bend = 1.5f;
		stock::vector2 tiling = { 1.0f, 1.0f };
		stock::vector2 offset;
		int32_t pictures [ STILL_PICTURES ] = { -1, -1, -1, -1 };
		uint32_t layers = 1;
		bool casts = true;
		bool clamps = false;
		bool blends = false;

	};

	struct still_picture {

		stock::name path;
		image::picture plain;

	};

	struct still_model {

		stock::name path;
		models::model data;
		bool failed = false;

	};

	struct still_material {

		stock::name path;
		models::material look;
		bool failed = false;

	};

	struct still_scene {

		stock::text root;
		stock::list < stock::vector3 > points;
		stock::list < stock::vector3 > normals;
		stock::list < stock::vector2 > uvs;
		stock::list < stock::vector4 > tangents;
		stock::list < stock::vector4 > tints;
		stock::list < stock::ray_triangle > triangles;
		stock::list < still_surface > surfaces;
		stock::list < still_picture > pictures;
		stock::list < still_model > models;
		stock::list < still_material > materials;
		stock::list < stock::text > problems;
		stock::ray_tree tree;
		solid_set solids;
		mesh_light light;
		stock::matrix4 lens;
		stock::vector3 clear;

	};

	stock::text looks_path ( const still_scene& scene, const stock::text& path );

	void looks_say ( still_scene& scene, const stock::text& problem );

	int32_t looks_picture ( still_scene& scene, stock::name path, const uint8_t* bytes, int64_t size );

	int32_t looks_picture_file ( still_scene& scene, const stock::text& path );

	const still_material& looks_material ( still_scene& scene, stock::name path );

	bool looks_wear ( still_scene& scene, stock::name path, still_surface& surface );

	stock::vector4 looks_texel ( const image::picture& from, int32_t x, int32_t y, bool clamps, bool light );

	stock::vector4 looks_sample ( const still_scene& scene, const still_surface& surface, int32_t which, stock::vector2 uv );

	stock::vector2 looks_uv ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit );

	float looks_open ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit );

	stock::vector4 looks_tint ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit );

	void looks_read ( const still_scene& scene, stock::vector2 uv, stock::vector4 tint, still_surface& surface );

}