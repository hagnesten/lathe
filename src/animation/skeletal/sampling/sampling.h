#pragma once

#include "stock/essentials/integers/integers.h"
#include "models/model/model.h"
#include "animation/skeletal/skeletons/skeletons.h"

namespace animation {

	float sampling_time ( float time, float length, bool loop );

	void sampling_clip ( const skeleton& on, const models::model_clip& clip, float time, pose& into );

	void sampling_value ( const skeleton& on, int32_t node, int32_t path, const float* value, int32_t parts, pose& into );

}