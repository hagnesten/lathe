#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"

#define ARMS_ROUNDS 8
#define ARMS_ROWS 6
#define ARMS_EASE 0.02f
#define ARMS_STRIDE 0.25f
#define ARMS_TURN 0.3f
#define ARMS_BEND 0.1f
#define ARMS_STILL 1.0e-4f
#define ARMS_NEAR 0.01f

namespace physics {

	struct arm_link {

		stock::vector3 anchor;
		stock::vector3 axis;
		float at = 0.0f;
		float lower = 0.0f;
		float upper = 0.0f;
		float step = 0.0f;
		bool slides = false;
		bool limit = false;
		bool stopped = false;

	};

	struct arm {

		stock::list < arm_link > links;
		stock::vector3 tip;
		stock::quaternion facing;

	};

	struct arm_goal {

		stock::vector3 place;
		stock::quaternion facing;
		bool turns = false;

	};

	void arms_reach ( arm& of, const arm_goal& goal );

	float arms_span ( const arm& of );

	void arms_steps ( arm& of, stock::vector3 move, stock::vector3 turn, float span, bool turns );

	bool arms_stop ( arm& of );

	void arms_bend ( arm& of, stock::vector3 move, float span );

	void arms_take ( arm& of );

	stock::vector3 arms_no_more ( stock::vector3 of, float most );

}