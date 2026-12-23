#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/dynamics/space/space.h"
#include "physics/dynamics/queries/queries.h"
#include "physics/vehicles/engines/engines.h"
#include "physics/vehicles/tires/tires.h"

#define DRIVING_RATE 480.0f
#define DRIVING_FACING 0.2f
#define DRIVING_STOP 10.0f
#define DRIVING_TURNING_BACK 0.5f
#define DRIVING_PAIR 0.05f
#define DRIVING_LEAST_SHARE 0.1f
#define DRIVING_STIRRED 0.002f
#define DRIVING_EASED 0.8f
#define DRIVING_BALANCE 12.0f

namespace physics {

	enum class vehicle_kind : uint8_t {

		WHEELS = 0,
		TRACKS = 1,
		HOVER = 2

	};

	enum class vehicle_split : uint8_t {

		OPEN = 0,
		LIMITED = 1,
		LOCKED = 2

	};

	struct vehicle_wheel {

		stock::vector3 home;
		float radius = 0.35f;
		float width = 0.22f;
		float mass = 18.0f;
		float up = 0.1f;
		float down = 0.15f;
		float hertz = 1.7f;
		float damping = 0.5f;
		float turn_most = 0.0f;
		bool driven = false;
		float brake = 1500.0f;
		float hold = 0.0f;
		float rolling = 0.015f;
		tire grip;

		float carries = 0.0f;
		float spin = 0.0f;
		float roll = 0.0f;
		float lift = 0.0f;
		tire_bend bend;

		float turn = 0.0f;
		bool touching = false;
		float load = 0.0f;
		float slip = 0.0f;
		float skid = 0.0f;
		query_hit ground;

	};

	struct vehicle {

		vehicle_kind kind = vehicle_kind::WHEELS;
		int32_t body = SPACE_NONE;
		stock::vector3 block;
		engine drive;
		gearbox box;
		bool automatic = true;
		vehicle_split split = vehicle_split::OPEN;
		float split_torque = 400.0f;
		float assist = 1.0f;
		float drag = 0.45f;
		float press = 0.0f;
		float lean = 0.6f;
		float sway = 0.3f;
		float balance = 0.0f;
		float steer_rate = 3.0f;
		float steer_ease = 30.0f;
		float thrust = 12000.0f;
		float turn_torque = 20000.0f;
		float turn_speed = 1.2f;
		float glide = 2.0f;

		float throttle = 0.0f;
		float steer = 0.0f;
		float brake = 0.0f;
		float hold = 0.0f;

		int32_t gear = 0;
		float engine_speed = 0.0f;
		float shifting = 0.0f;
		float steered = 0.0f;
		float speed = 0.0f;
		float carried = 0.0f;
		stock::list < vehicle_wheel > wheels;

	};

	struct driving_axes {

		stock::vector3 forward;
		stock::vector3 right;
		stock::vector3 up;

	};

	struct driving_wheel {

		stock::vector3 arm;
		stock::vector3 along;
		stock::vector3 across;
		stock::vector3 normal;
		stock::vector3 ground_speed;
		stock::vector3 total;
		float rest = 0.0f;
		float stiffness = 0.0f;
		float damping = 0.0f;
		float upright = 1.0f;
		float strain = 0.0f;
		float inertia = 0.0f;
		int32_t pair = -1;

	};

	struct driving_run {

		driving_axes axes;
		stock::vector3 velocity;
		stock::vector3 turning;
		stock::vector3 force;
		stock::vector3 torque;
		float throttle = 0.0f;
		float brake = 0.0f;
		float ratio = 0.0f;
		stock::list < driving_wheel > wheels;

	};

	void driving_step ( space& in, vehicle& of, float step );

	bool driving_asleep ( space& in, vehicle& of, float step );

	bool driving_stirred ( const space& in, const body& one, const vehicle& of );

	int32_t driving_slices ( float step );

	driving_axes driving_axes_of ( const pose& place );

	void driving_share_out ( const body& one, vehicle& of );

	void driving_springs ( const body& one, vehicle& of, float gravity, driving_run& run );

	void driving_steer ( const body& one, vehicle& of, float step );

	void driving_choose_gear ( vehicle& of, driving_run& run, float step );

	void driving_feel ( const space& in, const body& one, vehicle& of, driving_run& run );

	void driving_aim ( const vehicle& of, driving_run& run );

	void driving_swing ( driving_run& run, float step );

	void driving_push ( const body& one, driving_run& run, stock::vector3 force, stock::vector3 arm, float step );

	void driving_wheels ( const body& one, vehicle& of, driving_run& run, float step );

	void driving_turn_shafts ( vehicle& of, driving_run& run, float step );

	void driving_even ( vehicle& of, const driving_run& run, int32_t side, float most );

	void driving_join ( vehicle& of, const driving_run& run, float step );

	void driving_brakes ( vehicle& of, const driving_run& run, float step );

	void driving_hover ( const body& one, const vehicle& of, driving_run& run, float step );

	void driving_balance ( const body& one, const vehicle& of, stock::vector3 gravity, driving_run& run, float step );

	void driving_air ( const body& one, const vehicle& of, driving_run& run, float step );

	float driving_eased ( const vehicle& of, float strain );

	float driving_height ( const vehicle_wheel& of );

}