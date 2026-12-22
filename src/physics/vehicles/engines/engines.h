#pragma once

#include "stock/essentials/integers/integers.h"

#define ENGINES_GEARS_MOST 12
#define ENGINES_LOW_SHARE 0.6f
#define ENGINES_HIGH_SHARE 0.75f
#define ENGINES_IDLE_BAND 0.2f
#define ENGINES_LIMIT_BAND 0.02f
#define ENGINES_CLUTCH 2.0f
#define ENGINES_BITE 0.6f

namespace physics {

	struct engine {

		float torque = 300.0f;
		float idle = 94.0f;
		float peak = 420.0f;
		float limit = 680.0f;
		float inertia = 0.2f;
		float drag = 0.2f;

	};

	struct gearbox {

		int32_t gears = 5;
		float low = 3.6f;
		float high = 0.8f;
		float reverse = 3.4f;
		float axle = 3.7f;
		float shift_up = 600.0f;
		float shift_down = 230.0f;
		float shift_time = 0.25f;

	};

	float engines_share ( const engine& of, float speed );

	float engines_torque ( const engine& of, float speed, float throttle );

	float engines_run ( const engine& of, float speed, float throttle, float step );

	float engines_ratio ( const gearbox& of, int32_t gear );

	int32_t engines_shift ( const gearbox& of, int32_t gear, float wheel_speed );

	float engines_clutch ( const engine& of, float speed, float driven, float throttle );

}