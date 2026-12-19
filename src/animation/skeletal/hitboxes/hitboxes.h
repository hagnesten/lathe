#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/shelf/shelf.h"

#define HITBOXES_LEAST_RADIUS 0.02f
#define HITBOXES_LEAST_LENGTH 0.08f
#define HITBOXES_SHORTEST 0.000001f

namespace animation {

	struct bone_capsule {

		int32_t joint = -1;
		int32_t child = -1;
		stock::vector3 a;
		stock::vector3 b;
		float radius = HITBOXES_LEAST_RADIUS;

	};

	struct hit_capsule {

		int32_t joint = -1;
		stock::vector3 a;
		stock::vector3 b;
		float radius = 0.0f;

	};

	struct hit_found {

		int32_t joint = -1;
		float distance = 0.0f;
		stock::vector3 point;
		stock::vector3 normal;

	};

	void hitboxes_bones ( const shelf_model& model, stock::list < bone_capsule >& out );

	bool hitboxes_bone ( const shelf_model& model, const shelf_bone& sized, bone_capsule& out );

	void hitboxes_place ( const shelf_model& model, const stock::list < bone_capsule >& bones, const pose& posed, const stock::transform& body, stock::list < hit_capsule >& out );

	bool hitboxes_ray ( const stock::list < hit_capsule >& capsules, stock::vector3 from, stock::vector3 toward, float reach, hit_found& out );

	bool hitboxes_capsule_ray ( const hit_capsule& one, stock::vector3 from, stock::vector3 toward, float reach, float& distance );

	bool hitboxes_sphere_ray ( stock::vector3 center, float radius, stock::vector3 from, stock::vector3 toward, float& distance );

	int32_t hitboxes_nearest ( const stock::list < hit_capsule >& capsules, stock::vector3 point );

	stock::vector3 hitboxes_closest ( stock::vector3 a, stock::vector3 b, stock::vector3 point );

}