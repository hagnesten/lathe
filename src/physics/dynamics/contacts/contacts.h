#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/collision/manifolds/manifolds.h"
#include "physics/dynamics/bodies/bodies.h"

namespace physics {

	struct contact {

		int32_t a = -1;
		int32_t b = -1;
		uint64_t key_a = 0;
		uint64_t key_b = 0;
		manifold found;
		float friction = 0.6f;
		float restitution = 0.0f;
		bool touching = false;
		bool sensor = false;

	};

	struct contact_point_state {

		stock::vector3 anchor_a;
		stock::vector3 anchor_b;
		stock::vector3 turn_a [ 3 ];
		stock::vector3 turn_b [ 3 ];
		stock::vector3 spin_a [ 3 ];
		stock::vector3 spin_b [ 3 ];
		float base_separation = 0.0f;
		float masses [ 3 ] = { };
		float normal_impulse = 0.0f;
		float tangent_impulse [ 2 ] = { };
		float most_impulse = 0.0f;
		float relative_velocity = 0.0f;

	};

	struct contact_constraint {

		int32_t contact = -1;
		int32_t a = BODIES_FIXED;
		int32_t b = BODIES_FIXED;
		stock::vector3 directions [ 3 ];
		stock::vector3 push_a [ 3 ];
		stock::vector3 push_b [ 3 ];
		float friction = 0.0f;
		float restitution = 0.0f;
		softness soft;
		int32_t count = 0;
		contact_point_state points [ MANIFOLDS_POINTS_MOST ];

	};

	float contacts_rate ( const contact_constraint& one, const contact_point_state& point, int32_t row, stock::vector3 velocity_a, stock::vector3 spin_a, stock::vector3 velocity_b, stock::vector3 spin_b );

	void contacts_prepare ( const contact& from, int32_t index, const body& a, const body& b, const stock::list < motion >& motions, softness soft, contact_constraint& out );

	void contacts_warm ( contact_constraint& one, stock::list < motion >& motions );

	void contacts_solve ( contact_constraint& one, stock::list < motion >& motions, float inverse_step, float push_most, bool use_bias );

	void contacts_bounce ( contact_constraint& one, stock::list < motion >& motions, float threshold );

	void contacts_store ( const contact_constraint& one, contact& to );

	float contacts_mix_friction ( float a, float b );

	float contacts_mix_restitution ( float a, float b );

}