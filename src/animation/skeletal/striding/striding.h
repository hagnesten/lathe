#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define STRIDING_FEET_LEAST 2
#define STRIDING_FEET_MOST 64
#define STRIDING_GROUPS_MOST 16
#define STRIDING_STRIDE_SHARE 0.3f
#define STRIDING_LIFT_SHARE 0.15f
#define STRIDING_TIDY 0.25f
#define STRIDING_HURRY 1.5f
#define STRIDING_FIRM 0.002f
#define STRIDING_STRAIGHT 0.999f
#define STRIDING_LATE 2.5f
#define STRIDING_LOST 6.0f
#define STRIDING_SLOPE_MOST 1.2f
#define STRIDING_CENTER 0.02f
#define STRIDING_LOW 0.1f
#define STRIDING_SHORTEST 0.00001f

namespace animation {

	struct stride_rule {

		int32_t groups = 2;
		float stride = 0.0f;
		float lift = 0.0f;
		float time = 0.25f;
		float ride = 1.0f;
		float tilt = 1.0f;
		float settle = 0.15f;
		float weight = 1.0f;
		stock::vector3 pole;

	};

	struct stride_limb {

		int32_t top = -1;
		int32_t middle = -1;
		int32_t end = -1;
		int32_t group = 0;
		float length = 0.0f;
		float height = 0.0f;
		stock::vector3 home;

	};

	struct stride_plan {

		int32_t body = -1;
		float length = 0.0f;
		stock::list < stride_limb > limbs;

	};

	struct stride_body {

		stock::vector3d origin;
		stock::quaternion rotation;
		stock::vector3 scale = { 1.0f, 1.0f, 1.0f };

	};

	struct stride_ground {

		bool hit = false;
		stock::vector3d point;
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };

	};

	struct stride_lean {

		float rise = 0.0f;
		float along_x = 0.0f;
		float along_z = 0.0f;
		float spare = 0.0f;

	};

	struct stride_leg {

		stock::vector3d planted;
		stock::vector3d from;
		stock::vector3d home;
		stock::vector3 up = { 0.0f, 1.0f, 0.0f };
		float part = 1.0f;

	};

	struct stride_state {

		stride_lean lean;
		stock::list < stride_leg > legs;

	};

	struct stride_reading {

		float stride = 0.0f;
		float lift = 0.0f;
		float speed = 0.0f;
		float time = 0.0f;
		float wait = 0.0f;
		stock::vector3 up;
		stock::list < stock::vector3d > homes;
		stock::list < stock::vector3 > leads;

	};

	void striding_feet ( const skeleton& bones, stock::list < int32_t >& out );

	bool striding_plan ( const skeleton& bones, const stock::list < int32_t >& feet, int32_t groups, stride_plan& out );

	stride_limb striding_limb ( const skeleton& bones, const stock::list < stock::transform >& places, const stock::list < int32_t >& feet, int32_t foot );

	void striding_groups ( int32_t groups, stride_plan& into );

	void striding_read ( const stride_plan& plan, const stride_rule& rule, const stride_body& body, const stride_state& state, float step, stride_reading& out );

	void striding_carry ( const stride_reading& reading, stride_state& state );

	stock::vector3d striding_aim ( const stride_reading& reading, const stride_state& state, int32_t leg );

	void striding_step ( const stride_plan& plan, const stride_rule& rule, const stride_body& body, const stride_reading& reading, const stock::list < stride_ground >& grounds, float step, stride_state& state, stock::list < int32_t >& landed );

	void striding_start ( const stride_plan& plan, const stride_reading& reading, const stock::list < float >& behind, const stock::list < bool >& wants, stride_state& state );

	void striding_settle ( const stride_plan& plan, const stride_rule& rule, const stride_body& body, float share, stride_state& state );

	bool striding_lay ( const skeleton& bones, const stride_plan& plan, const stride_rule& rule, const stride_body& body, const stride_reading& reading, const stride_state& state, pose& posed );

	void striding_ride ( const skeleton& bones, const stride_plan& plan, const stride_state& state, pose& posed );

	void striding_lower ( const skeleton& bones, const stride_plan& plan, const stock::list < stock::transform >& feet, float share, pose& posed );

	void striding_move ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint, stock::vector3 by, pose& posed );

	stock::vector3d striding_foot ( const stride_reading& reading, const stride_leg& one );

	stock::vector3 striding_apart ( stock::vector3d to, stock::vector3d from );

	stock::vector3 striding_to_model ( const stride_body& body, stock::vector3d point );

	stock::vector3d striding_to_world ( const stride_body& body, stock::vector3 point );

}