#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define LIMBS_TWO_BONE 0u
#define LIMBS_AIM 1u
#define LIMBS_LOOK 2u
#define LIMBS_BODY 3u
#define LIMBS_HOLD 4u
#define LIMBS_CHAIN_MOST 8
#define LIMBS_ROUNDS 3
#define LIMBS_SHORTEST 0.00001f

namespace animation {

	struct limb_goal {

		uint32_t kind = LIMBS_TWO_BONE;
		int32_t joint = -1;
		stock::vector3 target;
		stock::vector3 pole;
		stock::vector3 axis = { 0.0f, 0.0f, 1.0f };
		float weight = 1.0f;
		int32_t chain = 1;
		float weights [ LIMBS_CHAIN_MOST ] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
		float limit = 0.0f;

	};

	struct limb_links {

		int32_t top = -1;
		int32_t middle = -1;
		int32_t end = -1;

	};

	bool limbs_solve ( const skeleton& bones, pose& posed, const limb_goal& goal );

	bool limbs_bend ( const skeleton& bones, pose& posed, const limb_links& links, stock::vector3 target, stock::vector3 pole, stock::quaternion held );

	bool limbs_two_bone ( const skeleton& bones, pose& posed, int32_t end, stock::vector3 target, stock::vector3 pole, float weight );

	bool limbs_aim ( const skeleton& bones, pose& posed, int32_t end, stock::vector3 axis, stock::vector3 target, int32_t chain, const float* weights, float limit, float weight );

	void limbs_turn ( const skeleton& bones, pose& posed, const stock::list < stock::transform >& places, int32_t joint, stock::quaternion turn );

	stock::quaternion limbs_between ( stock::vector3 from, stock::vector3 to );

	stock::quaternion limbs_part ( stock::quaternion turn, float amount );

	stock::quaternion limbs_clamp ( stock::quaternion turn, float limit );

}