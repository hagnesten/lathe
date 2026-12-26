#pragma once

#include "basics.h"
#include "math.h"

namespace lathe {

	enum camera_rig_way : uint32_t {

		CAMERA_RIG_ORBIT = 0,
		CAMERA_RIG_TRAIL = 1,
		CAMERA_RIG_WATCH = 2,
		CAMERA_RIG_RAIL = 3

	};

	struct camera_rig {

		entity target;
		entity second;
		entity rail;
		uint32_t way = CAMERA_RIG_ORBIT;
		float swing = 0.0f;
		float tilt = -0.25f;
		float lowest = -1.3f;
		float highest = 1.0f;
		float distance = 4.0f;
		float nearest = 0.4f;
		float edge = 1.3f;
		float settle = 0.15f;
		float turning = 0.1f;
		float trailing = 0.8f;
		float size = 0.2f;
		vector3 about = { 0.0f, 1.5f, 0.0f };
		vector3 side;
		uint32_t layers = 0xFFFFFFFFu;
		bool walls = true;
		bool held = false;
		bool spare [ 2 ] = { };
		float room = 0.0f;
		float along = 0.0f;
		vector3d focus;

		void look ( float across, float up ) {

			swing -= across;
			swing -= swing > 3.1415927f ? 6.2831853f : swing < -3.1415927f ? -6.2831853f : 0.0f;
			tilt = tilt + up < lowest ? lowest : tilt + up > highest ? highest : tilt + up;

		}

		vector3 ahead ( ) const {

			return { -sin ( swing ), 0.0f, -cos ( swing ) };

		}

	};

	struct hands_3d {

		float field_y = 50.0f;
		float close = 0.35f;
		float sway = 0.5f;
		float bob = 0.012f;
		float stride = 1.6f;
		bool casts = false;
		bool held = false;
		bool spare [ 2 ] = { };
		vector2 drag;
		vector2 drag_before;
		float walked = 0.0f;
		float walked_before = 0.0f;
		float going = 0.0f;
		float going_before = 0.0f;
		quaternion was;
		vector3d place;

	};

}