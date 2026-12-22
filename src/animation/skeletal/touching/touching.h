#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define TOUCHING_HIPS 0
#define TOUCHING_TRUNK 1
#define TOUCHING_HEAD 2
#define TOUCHING_THIGHS 3
#define TOUCHING_BOXES 5
#define TOUCHING_LEAN 0.5f
#define TOUCHING_THINNEST 0.01f
#define TOUCHING_NEAR 0.15f
#define TOUCHING_HANDS_NEAR 0.12f
#define TOUCHING_HANDS_FAR 0.35f

namespace animation {

	struct touch_box {

		int32_t lead = -1;
		int32_t points = 0;
		stock::vector3 low;
		stock::vector3 high;

	};

	struct touch_shape {

		touch_box boxes [ TOUCHING_BOXES ];
		stock::vector3 palms [ 2 ];

	};

	struct touch_side {

		const skeleton* bones = nullptr;
		const anatomy* body = nullptr;
		const touch_shape* shape = nullptr;
		const stock::list < stock::transform >* rest = nullptr;

	};

	void touching_regions ( const skeleton& bones, const anatomy& body, stock::list < int32_t >& out );

	int32_t touching_lead ( const anatomy& body, int32_t box );

	void touching_shape ( const models::model& from, const skeleton& bones, const anatomy& body, stock::quaternion facing, touch_shape& out );

	stock::vector3 touching_palm ( const touch_side& of, const stock::list < stock::transform >& places, int32_t side );

	float touching_beside ( const touch_box& box, stock::vector3 at );

	stock::vector3 touching_across ( const touch_box& from, const touch_box& to, stock::vector3 at, float size );

	float touching_faded ( float away, float near, float far );

	void touching_lay ( const touch_side& from, const stock::list < stock::transform >& given, const touch_side& to, stock::quaternion facing, float size, float reach, float weight, pose& posed );

	void touching_reach ( const touch_side& to, int32_t side, stock::vector3 moved, pose& posed );

}