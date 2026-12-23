#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/wide/wide.h"
#include "physics/collision/manifolds/manifolds.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/contacts/contacts.h"

#define LANES_STUCK 0.0001f
#define LANES_ALONG 0.01f

namespace physics {

	struct lane_motion {

		stock::wide_vector3 velocity;
		stock::wide_float linear_keep = { };
		stock::wide_vector3 spin;
		stock::wide_float angular_keep = { };

	};

	struct lane_moved {

		stock::wide_vector3 distance;
		stock::wide_vector3 turn;
		stock::wide_float turn_w = { };

	};

	struct lane_body {

		int32_t motions [ WIDE_LANES ] = { BODIES_FIXED, BODIES_FIXED, BODIES_FIXED, BODIES_FIXED };
		bool moves [ WIDE_LANES ] = { };
		stock::wide_vector3 push [ 3 ];

	};

	struct lane_arm {

		stock::wide_vector3 anchor;
		stock::wide_vector3 spin [ 3 ];

	};

	struct lane_point {

		lane_arm a;
		lane_arm b;
		stock::wide_float masses [ 3 ] = { };
		stock::wide_float separation = { };
		stock::wide_float impulses [ 3 ] = { };
		stock::wide_float most_impulse = { };
		stock::wide_float approach = { };
		stock::wide_float drive [ 2 ] = { };

	};

	struct contact_lanes {

		int32_t contacts [ WIDE_LANES ] = { -1, -1, -1, -1 };
		int32_t count = 0;
		bool bounces = false;
		bool driven = false;
		lane_body a;
		lane_body b;
		stock::wide_vector3 directions [ 3 ];
		stock::wide_float friction = { };
		stock::wide_float restitution = { };
		stock::wide_float bias_rate = { };
		stock::wide_float mass_scale = { };
		stock::wide_float impulse_scale = { };
		stock::wide_float share = { };
		stock::wide_float whole_mass = { };
		stock::wide_vector3 whole_spin_a;
		stock::wide_vector3 whole_spin_b;
		lane_point points [ MANIFOLDS_POINTS_MOST ];

	};

	struct lane_softness {

		softness loose;
		softness firm;

	};

	void lanes_prepare ( const stock::list < contact >& contacts, const stock::list < body >& bodies, const stock::list < motion >& motions, const lane_softness& soft, contact_lanes& one );

	void lanes_directions ( const contact& of, const body& a, const body& b, stock::vector3* out );

	void lanes_body ( const motion& from, const contact_lanes& one, int32_t lane, lane_body& out, stock::wide_vector3* inertia );

	void lanes_arm ( const stock::wide_vector3* inertia, const stock::wide_vector3* directions, lane_arm& arm );

	lane_motion lanes_motion ( const stock::list < motion >& motions, const lane_body& of );

	lane_moved lanes_moved ( const stock::list < motion >& motions, const lane_body& of );

	void lanes_keep ( stock::list < motion >& motions, const lane_body& of, lane_motion now );

	stock::wide_vector3 lanes_turned_back ( const lane_moved& by, const stock::wide_vector3& way );

	stock::wide_vector3 lanes_rate ( const lane_point& point, const lane_motion& a, const lane_motion& b );

	void lanes_push ( const contact_lanes& one, const lane_point& point, int32_t row, stock::wide_float impulse, lane_motion& a, lane_motion& b );

	stock::wide_float lanes_bias ( const contact_lanes& one, stock::wide_float separation, float inverse_step, float push_most, bool use_bias );

	void lanes_solve_whole ( contact_lanes& one, const stock::wide_float* biases, bool use_bias, lane_motion& a, lane_motion& b );

	void lanes_warm ( contact_lanes& one, stock::list < motion >& motions );

	void lanes_solve ( contact_lanes& one, stock::list < motion >& motions, float inverse_step, float push_most, bool use_bias );

	void lanes_bounce ( contact_lanes& one, stock::list < motion >& motions, float threshold );

	void lanes_store ( const contact_lanes& one, stock::list < contact >& contacts );

}