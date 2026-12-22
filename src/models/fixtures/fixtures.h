#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "models/model/model.h"

#define FIXTURE_LUMENS_PER_WATT 683.0f
#define FIXTURE_REACH 3.0f
#define FIXTURE_RANGE_LEAST 0.01f
#define FIXTURE_RANGE_MOST 10000.0f
#define FIXTURE_STRENGTH_MOST 1000.0f
#define FIXTURE_FIELD_LEAST 1.0f
#define FIXTURE_FIELD_MOST 170.0f
#define FIXTURE_FAR_MOST 1000000.0f

namespace models {

	bool fixture_place ( const model& made, int32_t node, stock::vector3 ahead, stock::vector3 up, stock::transform& out );

	void fixture_lamp_reach ( model_lamp& lamp, float power, float range );

	float fixture_lamp_power ( const model_lamp& lamp );

	float fixture_fade ( float part );

	void fixture_lamp_settle ( model_lamp& lamp );

	void fixture_camera_settle ( model_camera& camera );

	void fixture_scale ( model& made, float scale );

	float fixture_real ( double value, float fallback );

}