#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "jobs/gang/gang.h"
#include "physics/collision/manifolds/manifolds.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/contacts/contacts.h"
#include "physics/dynamics/colors/colors.h"
#include "physics/dynamics/exact/exact.h"
#include "physics/dynamics/lanes/lanes.h"

namespace physics {

	enum class solve_work : uint8_t {

		MOTIONS_READY,
		JOINTS_READY,
		GEARS_READY,
		CONTACTS_READY,
		PULL,
		JOINTS_WARM,
		GEARS_WARM,
		CONTACTS_WARM,
		JOINTS_SOLVE,
		GEARS_SOLVE,
		EXACT_SOLVE,
		EXACT_SETTLE,
		CONTACTS_SOLVE,
		MOVE,
		JOINTS_DONE,
		GEARS_DONE,
		BOUNCE,
		CONTACTS_DONE,
		MOTIONS_DONE

	};

	struct solve_stage {

		solve_work work = solve_work::MOTIONS_READY;
		bool use_bias = false;
		int32_t from = 0;
		int32_t count = 0;
		int32_t grain = 1;

	};

	struct body_pair {

		int32_t a = -1;
		int32_t b = -1;
		int64_t part = -1;

	};

	struct near_pair {

		int32_t a = -1;
		int32_t b = -1;

	};

	struct touch_plan {

		int32_t pair = -1;
		int32_t before = -1;

	};

	struct lane_group {

		int32_t first = 0;
		int32_t count = 0;

	};

	struct step_hand {

		stock::list < int32_t > found;
		stock::list < int32_t > faces;
		stock::list < int64_t > parts;
		stock::list < body_pair > pairs;
		stock::list < near_pair > near;
		collide_room clip;

	};

	struct body_stop {

		int32_t body = -1;
		float part = 1.0f;

	};

	struct step_room {

		float step = 0.0f;
		jobs::gang gang;
		step_hand hands [ GANG_MOST ];
		stock::list < body_pair > pairs;
		stock::list < body_pair > spare;
		stock::list < body_pair > watched;
		stock::list < stock::list < int32_t > > near;
		bool near_known = false;
		stock::list < int32_t > counts;
		stock::list < touch_plan > plan;
		stock::list < contact > fresh;
		stock::list < motion > motions;
		stock::list < int32_t > pushing;
		coloring contact_colors;
		stock::list < lane_group > groups;
		stock::list < int32_t > group_starts;
		stock::list < contact_lanes > lanes;
		stock::list < int32_t > active_joints;
		stock::list < int32_t > active_gears;
		coloring joint_colors;
		exact_room exact;
		stock::list < solve_stage > stages;
		stock::list < int32_t > islands;
		stock::list < uint8_t > island_awake;
		stock::list < uint8_t > marks;
		stock::list < body_stop > stops;
		stock::list < uint64_t > apart;
		stock::list < float > island_rest;

		step_room ( ) = default;

		step_room ( const step_room& ) {

		}

		step_room& operator = ( const step_room& ) {

			near_known = false;

			return *this;

		}

	};

}