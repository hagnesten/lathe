#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/hitboxes/hitboxes.h"

#define SWAYING_GRAVITY 9.81f
#define SWAYING_JUMP 2.0f
#define SWAYING_SHORTEST 0.0001f

namespace animation {

	struct sway_rule {

		int32_t joint = -1;
		float pull = 3.0f;
		float damping = 0.5f;
		float air = 0.1f;
		float gravity = 0.0f;
		float limit = 1.0f;
		float weight = 1.0f;
		bool clear = true;

	};

	struct sway_tip {

		stock::vector3d at;
		stock::vector3 speed;
		stock::vector3 trail;

	};

	struct sway_hold {

		stock::vector3 from;
		stock::vector3 goal;
		float reach = 0.0f;
		float limit = 0.0f;

	};

	void swaying_chain ( const skeleton& bones, int32_t joint, stock::list < int32_t >& out );

	stock::vector3 swaying_end ( const skeleton& bones, const pose& posed, int32_t joint );

	stock::vector3 swaying_hold ( const sway_hold& held, const stock::list < hit_capsule >& around, stock::vector3 tip );

	void swaying_step ( const skeleton& bones, pose& posed, const stock::transform& body, stock::vector3d origin, const sway_rule& rule, const stock::list < int32_t >& chain, const stock::list < hit_capsule >& around, float step, stock::list < sway_tip >& tips );

}