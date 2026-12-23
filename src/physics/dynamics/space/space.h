#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/strings/text/text.h"
#include "jobs/pool/pool.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/shapes/shapes.h"
#include "physics/geometry/meshes/meshes.h"
#include "physics/geometry/fields/fields.h"
#include "physics/collision/tree/tree.h"
#include "physics/collision/manifolds/manifolds.h"
#include "physics/dynamics/bodies/bodies.h"
#include "physics/dynamics/contacts/contacts.h"
#include "physics/dynamics/joints/joints.h"
#include "physics/dynamics/gears/gears.h"
#include "physics/dynamics/room/room.h"

#define SPACE_NONE -1
#define SPACE_ROTATION_MOST 0.785398163f
#define SPACE_RECORD_BYTES 178
#define SPACE_RECORD_SENSOR 1
#define SPACE_RECORD_PART 2
#define SPACE_RECORD_BLOCK 4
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
		stock::vector3 block;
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

	struct space_key {

		uint64_t key = 0;
		int32_t index = -1;

	};

	struct space_frame {

		stock::vector3 gravity;
		stock::vector3 speeding;
		stock::vector3 spin;
		stock::vector3 spinning_up;
		tree broad;

	};

	struct space {

		space_settings settings;
		stock::list < body > bodies;
		stock::list < int32_t > free_bodies;
		stock::list < hull > hulls;
		stock::list < stock::shared < mesh > > meshes;
		stock::list < stock::list < shape > > extras;
		stock::list < int32_t > free_extras;
		stock::list < joint > joints;
		stock::list < int32_t > free_joints;
		tree broad;
		stock::list < space_frame > frames;
		stock::list < contact > contacts;
		stock::list < contact_event > events;
		stock::list < joint_event > broken;
		stock::list < uint64_t > apart;
		stock::list < uint64_t > parted;
		uint64_t next_key = 1;
		stock::list < int32_t > placed;
		stock::list < int32_t > strayed;
		int64_t steps = 0;
		stock::list < int32_t > order;
		stock::list < int32_t > ranks;
		bool ordered = false;
		bool quiet = false;
		step_room room;

	};

	void space_start ( space& into, const space_settings& settings );

	int32_t space_add_hull ( space& into, const stock::vector3* points, int32_t count, stock::text& why );

	int32_t space_keep_hull ( space& into, hull&& made );

	const hull* space_hull_of ( const space& in, const shape& one );

	const mesh* space_mesh_of ( const space& in, const shape& one );

	void space_keep_mesh ( space& into, const stock::shared < mesh >& made, shape& out );

	bool space_shape_field ( space& into, const field_definition& given, shape& out, stock::text& why );

	bool space_shape_mesh ( space& into, const stock::vector3* points, int32_t point_count, const int32_t* corners, int32_t face_count, shape& out, stock::text& why );

	int32_t space_add_body ( space& into, const body_definition& made );

	void space_set_body ( space& in, int32_t index, const body_definition& made );

	bool space_remove_body ( space& from, int32_t index );

	body* space_body ( space& in, int32_t index );

	const body* space_body ( const space& in, int32_t index );

	int32_t space_find ( space& in, uint64_t key );

	int32_t space_count ( const space& in );

	void space_set_pose ( space& in, int32_t index, const pose& place, stock::vector3 block = { } );

	void space_set_velocity ( space& in, int32_t index, stock::vector3 velocity, stock::vector3 angular_velocity );

	void space_push ( space& in, int32_t index, stock::vector3 force, stock::vector3 torque );

	void space_impulse ( space& in, int32_t index, stock::vector3 impulse, stock::vector3 point );

	void space_wake ( space& in, int32_t index );

	int32_t space_add_joint ( space& into, const joint_definition& made );

	bool space_remove_joint ( space& from, int32_t index );

	joint* space_joint ( space& in, int32_t index );

	void space_measure_box ( const space& in, body& one );

	void space_place_box ( space& in, int32_t index );

	tree& space_tree ( space& in, int32_t frame );

	const tree& space_tree ( const space& in, int32_t frame );

	stock::vector3 space_fling ( const space_frame& of, stock::vector3 at );

	stock::vector3 space_pull ( const space& in, int32_t frame, stock::vector3 at, float gravity_scale );

	void space_put_in_order ( space& in );

	void space_step ( space& in, float step, jobs::pool* workers = nullptr );

	bool space_strikes ( const body& a, const body& b, const contact& touch, float step );

	bool space_at_rest ( space& in );

	void space_islands ( space& in, float step );

	void space_prepare ( space& in );

	int32_t space_island_root ( space& in, int32_t index );

	void space_island_join ( space& in, int32_t a, int32_t b );

	void space_sleep ( space& in );

	bool space_pair_before ( uint64_t a1, uint64_t b1, uint64_t a2, uint64_t b2 );

	bool space_contact_before ( const contact& x, const contact& y );

	uint64_t space_hash ( const space& in );

	void space_save_contacts ( const space& in, stock::list < uint8_t >& out );

	uint8_t space_contact_flags ( const contact& touch );

	int32_t space_record_size ( const uint8_t* bytes, int32_t left );

	contact space_record_contact ( const uint8_t* bytes );

	bool space_load_contacts ( space& in, const uint8_t* bytes, int32_t size );

	bool space_holds_contacts ( const space& in, const uint8_t* bytes, int32_t size );

	void space_save_joints ( const space& in, stock::list < uint8_t >& out );

	bool space_load_joints ( space& in, const uint8_t* bytes, int32_t size );

	stock::list < space_key > space_joint_keys ( const space& in );

	void space_sort_keys ( stock::list < space_key >& keys );

	int32_t space_find_key ( const stock::list < space_key >& keys, uint64_t key );

	void space_find_apart ( space& in );

	void space_place_all ( space& in );

	uint64_t space_pair_key ( int32_t a, int32_t b );

	void space_break ( space& in, const stock::list < int32_t >& joints );

}