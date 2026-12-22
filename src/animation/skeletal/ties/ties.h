#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define TIES_FOLLOW 0u
#define TIES_POINT 1u
#define TIES_TWIST 2u
#define TIES_KINDS 3u
#define TIES_SHORTEST 0.00001f

namespace animation {

	struct tie_rule {

		uint32_t kind = TIES_FOLLOW;
		int32_t joint = -1;
		int32_t source = -1;
		stock::transform place;
		stock::vector3 offset;
		stock::quaternion turned;
		stock::vector3 across = { 1.0f, 1.0f, 1.0f };
		float turn = 1.0f;
		stock::vector3 axis = { 0.0f, 0.0f, 1.0f };
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float weight = 1.0f;
		bool keep = true;

	};

	bool ties_solve ( const skeleton& bones, pose& posed, const tie_rule& rule );

	bool ties_follow ( const skeleton& bones, pose& posed, const tie_rule& rule );

	bool ties_point ( const skeleton& bones, pose& posed, const tie_rule& rule );

	bool ties_twist ( const skeleton& bones, pose& posed, const tie_rule& rule );

	float ties_twist_angle ( stock::quaternion turn, stock::vector3 axis );

	stock::transform ties_source ( const stock::list < stock::transform >& places, const tie_rule& rule );

}