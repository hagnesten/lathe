#pragma once

#include "stock/essentials/integers/integers.h"

#define TIRES_REACH 0.3f
#define TIRES_BEND_MOST 3.0f
#define TIRES_DAMPING 0.3f
#define TIRES_LEAST 0.0001f

namespace physics {

	struct tire {

		float grip = 1.1f;
		float side_grip = 1.0f;
		float slip = 0.1f;
		float side_slip = 0.14f;
		float slide = 0.8f;

	};

	struct tire_bend {

		float along = 0.0f;
		float across = 0.0f;

	};

	struct tire_facts {

		float load = 0.0f;
		float slip = 0.0f;
		float side_slip = 0.0f;
		float rolling = 0.0f;
		float mass = 0.0f;
		float side_mass = 0.0f;

	};

	struct tire_push {

		float along = 0.0f;
		float across = 0.0f;
		float share = 0.0f;

	};

	float tires_curve ( float share, float slide );

	tire_push tires_run ( const tire& of, const tire_facts& now, float step, tire_bend& bend );

}