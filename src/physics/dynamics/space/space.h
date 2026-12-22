#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/collision/tree/tree.h"
#include "physics/collision/manifolds/manifolds.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/contacts/contacts.h"
#include "physics/dynamics/joints/joints.h"
#include "physics/dynamics/gears/gears.h"

#define SPACE_NONE -1
#define SPACE_ROTATION_MOST 0.785398163f
#define SPACE_RECORD_BYTES 178
#define SPACE_JOINT_BYTES 136

namespace physics {

	struct space_settings {

		stock::vector3 gravity = { 0.0f, -9.81f, 0.0f };
		int32_t substeps = 4;
		float contact_hertz = 30.0f;
		float contact_damping = 10.0f;
		float joint_hertz = 60.0f;
		float joint_damping = 2.0f;
		float push_most = 3.0f;
		float bounce_threshold = 1.0f;
		float sleep_speed = 0.05f;
		float sleep_after = 0.5f;
		float speculative = 0.02f;
		float margin = 0.1f;
		float speed_most = 400.0f;
		bool sleeping = true;
		uint32_t layers [ SHAPES_LAYERS ] = {

			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
			0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu

		};

	};

	struct contact_event {

		int32_t a = -1;
		int32_t b = -1;
		uint64_t key_a = 0;
		uint64_t key_b = 0;
		bool begin = true;
		bool sensor = false;
		stock::vector3 point;
		stock::vector3 normal;
		float speed = 0.0f;
		float sliding = 0.0f;

	};

	struct joint_event {

		int32_t joint = -1;
		uint64_t key = 0;
		float force = 0.0f;
		float torque = 0.0f;

	};

	struct body_pair {

		int32_t a = -1;
		int32_t b = -1;
		uint64_t key_a = 0;
		uint64_t key_b = 0;

	};

	struct space_key {

		uint64_t key = 0;
		int32_t index = -1;

	};

	struct space {

		space_settings settings;
		stock::list < body > bodies;
		stock::list < int32_t > free_bodies;
		stock::list < hull > hulls;
		stock::list < joint > joints;
		stock::list < int32_t > free_joints;
		tree broad;
		stock::list < contact > contacts;
		stock::list < contact_event > events;
		stock::list < joint_event > broken;
		stock::list < uint64_t > apart;
		uint64_t next_key = 1;
		int64_t steps = 0;
		stock::list < body_pair > pairs;
		stock::list < contact > fresh;
		stock::list < int32_t > found;
		stock::list < motion > motions;
		stock::list < contact_constraint > constraints;
		stock::list < int32_t > active_joints;
		stock::list < int32_t > active_gears;
		stock::list < int32_t > islands;
		stock::list < uint8_t > island_awake;
		stock::list < float > island_rest;
		collide_room room;

	};

	void space_start ( space& into, const space_settings& settings );

	int32_t space_add_hull ( space& into, const stock::vector3* points, int32_t count, stock::text& why );

	int32_t space_keep_hull ( space& into, hull&& made );

	const hull* space_hull_of ( const space& in, const shape& one );

	int32_t space_add_body ( space& into, const body_definition& made );

	void space_set_body ( space& in, int32_t index, const body_definition& made );

	bool space_remove_body ( space& from, int32_t index );

	body* space_body ( space& in, int32_t index );

	const body* space_body ( const space& in, int32_t index );

	int32_t space_find ( const space& in, uint64_t key );

	int32_t space_count ( const space& in );

	void space_set_pose ( space& in, int32_t index, const pose& place );

	void space_set_velocity ( space& in, int32_t index, stock::vector3 velocity, stock::vector3 angular_velocity );

	void space_push ( space& in, int32_t index, stock::vector3 force, stock::vector3 torque );

	void space_impulse ( space& in, int32_t index, stock::vector3 impulse, stock::vector3 point );

	void space_wake ( space& in, int32_t index );

	int32_t space_add_joint ( space& into, const joint_definition& made );

	bool space_remove_joint ( space& from, int32_t index );

	joint* space_joint ( space& in, int32_t index );

	void space_update_box ( space& in, int32_t index );

	bool space_pair_allowed ( const space& in, int32_t a, int32_t b );

	bool space_queries ( const body& one );

	void space_step ( space& in, float step );

	void space_find_pairs ( space& in );

	void space_collide ( space& in );

	void space_collide_pair ( space& in, const body_pair& pair, const contact* before );

	void space_islands ( space& in );

	int32_t space_island_root ( space& in, int32_t index );

	void space_island_join ( space& in, int32_t a, int32_t b );

	void space_solve ( space& in, float step );

	void space_integrate ( space& in, float step );

	void space_finish ( space& in, float step );

	void space_sleep ( space& in );

	bool space_pair_before ( uint64_t a1, uint64_t b1, uint64_t a2, uint64_t b2 );

	uint64_t space_hash ( const space& in );

	void space_save_contacts ( const space& in, stock::list < uint8_t >& out );

	bool space_load_contacts ( space& in, const uint8_t* bytes, int32_t size );

	void space_save_joints ( const space& in, stock::list < uint8_t >& out );

	bool space_load_joints ( space& in, const uint8_t* bytes, int32_t size );

	stock::list < space_key > space_joint_keys ( const space& in );

	void space_sort_keys ( stock::list < space_key >& keys );

	int32_t space_find_key ( const stock::list < space_key >& keys, uint64_t key );

	void space_find_apart ( space& in );

	uint64_t space_pair_key ( int32_t a, int32_t b );

	void space_break ( space& in, const stock::list < int32_t >& joints );

}