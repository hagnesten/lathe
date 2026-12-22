#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "animation/skeletal/skeletons/skeletons.h"

namespace animation {

	struct mirror_link {

		int32_t from = -1;
		stock::transform rest;
		stock::vector3 from_rest;
		stock::quaternion before;
		stock::quaternion after;

	};

	stock::quaternion mirroring_turn ( stock::quaternion turn );

	void mirroring_plan ( const skeleton& bones, const stock::list < stock::transform >& rest, const stock::list < int32_t >& partners, stock::list < mirror_link >& out );

	void mirroring_pose ( const stock::list < mirror_link >& plan, const pose& from, pose& out );

}