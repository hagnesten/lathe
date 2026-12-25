#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/matrices/matrices.h"
#include "physics/geometry/frames/frames.h"
#include "physics/dynamics/bodies/bodies.h"

#define JOINTS_PHASE_NOW 1.0e30f
#define JOINTS_STILL 1.0e-4f

namespace physics {

	enum class joint_kind : uint8_t {

		FIXED,
		HINGE,
		SLIDER,
		BALL,
		DISTANCE,
		SPRING,
		CONE,
		PULL,
		GEAR,
		WHEEL,
		PER_AXIS

	};

	enum class axis_hold : uint8_t {

		LOOSE,
		RANGED,
		HELD

	};

	struct joint_spring {

		bool on = false;
		float hertz = 0.0f;
		float damping = 1.0f;
		float most = FRAMES_HUGE;
		float target = 0.0f;

	};

	struct joint_drive {

		bool on = false;
		bool lifts = false;
		float hertz = 4.0f;
		float damping = 1.0f;
		float most = FRAMES_HUGE;
		float target = 0.0f;

	};

	struct joint_axes {

		axis_hold move [ 3 ] = { axis_hold::HELD, axis_hold::HELD, axis_hold::HELD };
		axis_hold turn [ 3 ] = { axis_hold::LOOSE, axis_hold::LOOSE, axis_hold::LOOSE };
		float move_low [ 3 ] = { };
		float move_high [ 3 ] = { };
		float swing [ 2 ] = { };
		joint_spring move_spring [ 3 ];
		float move_most = FRAMES_HUGE;
		bool pose = false;
		float pose_hertz = 0.0f;
		float pose_damping = 1.0f;
		float pose_most = FRAMES_HUGE;
		stock::quaternion pose_target;
		stock::vector3 pose_spin;

	};

	struct joint_memory {

		stock::vector3 linear_impulse;
		stock::vector3 angular_impulse;
		float side_impulse [ 2 ] = { };
		float lower_impulse = 0.0f;
		float upper_impulse = 0.0f;
		float motor_impulse = 0.0f;
		float axial_impulse = 0.0f;
		float spring_impulse = 0.0f;
		float move_low_impulse [ 3 ] = { };
		float move_high_impulse [ 3 ] = { };
		float move_spring_impulse [ 3 ] = { };
		float move_lock_impulse [ 3 ] = { };
		float swing_low_impulse [ 2 ] = { };
		float swing_high_impulse [ 2 ] = { };
		stock::vector3 pose_impulse;

	};

	struct joint_traits {

		joint_kind kind = joint_kind::BALL;
		int32_t a = -1;
		int32_t b = -1;
		bool limit = false;
		float lower = 0.0f;
		float upper = 0.0f;
		bool motor = false;
		float motor_speed = 0.0f;
		float motor_most = 0.0f;
		float length = -1.0f;
		float hertz = 0.0f;
		float damping = 0.0f;
		bool collide = false;
		bool exact = false;
		bool settled = false;
		joint_drive drive;
		float bend = 0.0f;
		float bend_damping = 0.0f;
		uint64_t key = 0;
		float strength = 0.0f;
		float turn_strength = 0.0f;
		joint_axes axes;
		int32_t gears [ 2 ] = { -1, -1 };
		float teeth [ 2 ] = { 1.0f, 1.0f };
		float phase = JOINTS_PHASE_NOW;

	};

	struct joint_definition : joint_traits {

		stock::vector3 block;
		stock::vector3 anchor;
		stock::vector3 anchor_b;
		stock::vector3 axis = { 0.0f, 1.0f, 0.0f };
		stock::vector3 side;

	};

	struct joint_hold {

		stock::vector3 local_anchor_a;
		stock::vector3 local_anchor_b;
		stock::quaternion frame_a;
		stock::quaternion frame_b;

	};

	struct joint : joint_traits, joint_memory, joint_hold {

		bool alive = false;
		bool direct = false;
		bool drive_full = false;
		bool stop_left = false;
		int8_t stop = 0;
		float drive_stiff = 0.0f;
		float drive_ease = 0.0f;
		float drive_lift = 0.0f;
		float force = 0.0f;
		float torque = 0.0f;
		int32_t motion_a = BODIES_FIXED;
		int32_t motion_b = BODIES_FIXED;
		stock::vector3 anchor_a;
		stock::vector3 anchor_b;
		stock::vector3 delta_center;
		stock::quaternion rotation_a;
		stock::quaternion rotation_b;
		softness soft;
		softness spring_soft;
		softness move_soft [ 3 ];
		softness pose_soft;

	};

	struct joint_frame {

		stock::vector3 anchor_a;
		stock::vector3 anchor_b;
		stock::vector3 apart;
		stock::quaternion frame_a;
		stock::quaternion frame_b;
		stock::vector3 axis;
		stock::vector3 side [ 2 ];

	};

	struct joint_push {

		stock::vector3 offset_a;
		stock::vector3 offset_b;
		stock::vector3 linear;
		stock::vector3 angular;

	};

	stock::quaternion joints_facing ( stock::vector3 axis, stock::vector3 side );

	void joints_set_axes ( joint_traits& one );

	joint joints_make ( const joint_definition& made, const body& a, const body& b );

	joint_push joints_push ( const joint& one, const joint_frame& now );

	void joints_measure ( joint& one, const stock::list < motion >& motions, float inverse_step );

	stock::vector3 joints_lean ( const joint_frame& now );

	stock::vector3 joints_turned ( const joint_frame& now );

	bool joints_drives ( const joint& one, const body& a, const body& b );

	float joints_drive_off ( const joint& one, const joint_frame& now );

	float joints_drive_most ( const joint& one );

	float joints_drive_speed ( const joint& one, const joint_frame& now, float step );

	void joints_align ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias );

	void joints_turn ( motion& a, motion& b, stock::vector3 impulse );

	void joints_prepare ( joint& one, const body& a, const body& b, softness soft, float step );

	joint_frame joints_frame ( const joint& one, const stock::list < motion >& motions );

	void joints_warm ( joint& one, stock::list < motion >& motions );

	void joints_solve ( joint& one, stock::list < motion >& motions, float step, float inverse_step, bool use_bias );

	float joints_twist ( stock::quaternion frame_a, stock::quaternion frame_b );

	stock::matrix3 joints_safe_inverse ( const stock::matrix3& k );

	void joints_solve_two ( float k00, float k01, float k11, float r0, float r1, float& out0, float& out1 );

	void joints_point ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias );

	void joints_weld ( joint& one, motion& a, motion& b, const joint_frame& now, bool use_bias );

	void joints_hinge ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias );

	void joints_slider ( joint& one, motion& a, motion& b, const joint_frame& now, float step, float inverse_step, bool use_bias );

	void joints_distance ( joint& one, motion& a, motion& b, const joint_frame& now, float inverse_step, bool use_bias );

	float joints_limit ( float gap, float rate, float mass, float accumulated, softness soft, float inverse_step, bool use_bias, float& total );

	float joints_row_mass ( const motion& a, const motion& b, stock::vector3 turn_a, stock::vector3 turn_b, stock::vector3 direction );

}