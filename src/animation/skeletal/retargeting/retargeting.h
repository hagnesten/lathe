#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/faces/faces.h"
#include "animation/skeletal/fits/fits.h"
#include "animation/skeletal/touching/touching.h"

#define RETARGETING_RATE 60.0f
#define RETARGETING_SAMPLES_MOST 36000
#define RETARGETING_FOOT_NEAR 0.0001f

namespace animation {

	struct retarget_end {

		const skeleton* bones = nullptr;
		const anatomy* body = nullptr;
		stock::list < stock::transform > rest;
		float leg = 0.0f;

	};

	struct retarget_link {

		int32_t low = -1;
		int32_t high = -1;
		float share = 0.0f;
		float weight = 1.0f;
		stock::quaternion align;
		stock::quaternion turned;

	};

	struct retarget_plan {

		retarget_end from;
		retarget_end to;
		stock::list < retarget_link > links;
		stock::quaternion facing;
		float size = 1.0f;
		body_fit fit;
		touch_shape from_shape;
		touch_shape to_shape;
		face_plan face;

	};

	void retargeting_end ( const skeleton& bones, const anatomy& body, retarget_end& out );

	float retargeting_heading ( const retarget_end& end );

	bool retargeting_plan ( const skeleton& from, const anatomy& from_body, const skeleton& to, const anatomy& to_body, retarget_plan& out, stock::text& why );

	void retargeting_trunk ( retarget_plan& into );

	void retargeting_limb ( int32_t part, int32_t next, retarget_plan& into );

	void retargeting_fit ( const body_fit& fit, retarget_plan& into );

	void retargeting_pose ( const retarget_plan& plan, const pose& from, pose& out );

	bool retargeting_clip ( const retarget_plan& plan, const models::model_clip& from, models::model_clip& out, stock::text& why );

}