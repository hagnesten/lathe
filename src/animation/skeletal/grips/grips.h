#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/vectors/vectors.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define GRIPS_MOST 64
#define GRIPS_AXES 3
#define GRIPS_TRAVEL_LEAST 0.0001f

namespace animation {

	struct wiring;

	struct wiring_grip {

		stock::text name;
		stock::text joint;
		int32_t controls [ GRIPS_AXES ] = { -1, -1, -1 };
		float travel [ GRIPS_AXES ] = { 1.0f, 1.0f, 1.0f };
		float offset [ GRIPS_AXES ] = { 0.0f, 0.0f, 0.0f };
		int32_t joint_at = -1;

	};

	bool grips_read ( const stock::json_document& json, int32_t node, wiring& into, stock::text& why );

	bool grips_read_vector ( const stock::json_document& json, int32_t node, float* out );

	bool grips_fine ( const wiring& in, const wiring_grip& one, int32_t except, stock::text& why );

	void grips_write ( const wiring& from, stock::json_writer& to );

	int32_t grips_find ( const wiring& in, const char* name );

	void grips_drop_control ( wiring& in, int32_t control );

	bool grips_bind ( wiring& in, const skeleton& bones, stock::text& why );

	stock::vector3 grips_place ( const wiring_grip& one, const skeleton& bones, const pose& posed );

	float grips_value ( const wiring& in, const wiring_grip& one, int32_t axis, float start, float moved );

}