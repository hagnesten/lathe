#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "physics/dynamics/joints/joints.h"
#include "physics/dynamics/space/space.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/hitboxes/hitboxes.h"

#define RAGDOLLS_BALL 0u
#define RAGDOLLS_HINGE 1u
#define RAGDOLLS_SWING 1.2f
#define RAGDOLLS_PARTS_MOST 64
#define RAGDOLLS_BODY_FLOATS 13
#define RAGDOLLS_JOINT_FLOATS 8
#define RAGDOLLS_REACTION_BYTES 28
#define RAGDOLLS_REACTIONS_MOST 32
#define RAGDOLLS_REACH 3
#define RAGDOLLS_STILL 0.0001f
#define RAGDOLLS_FILE_MOST 1048576

namespace animation {

	struct ragdoll_part {

		int32_t joint = -1;
		int32_t parent = -1;
		stock::vector3 a;
		stock::vector3 b;
		float radius = HITBOXES_LEAST_RADIUS;
		float mass = 1.0f;
		uint32_t kind = RAGDOLLS_BALL;
		stock::vector3 axis = { 1.0f, 0.0f, 0.0f };
		float lower = -1.0f;
		float upper = 1.0f;
		float swing = RAGDOLLS_SWING;
		float muscle = 1.0f;
		stock::quaternion rest;
		stock::vector3 anchor;

	};

	struct ragdoll_plan {

		stock::list < ragdoll_part > parts;
		float mass = 70.0f;

	};

	struct shelf_ragdoll {

		stock::text path;
		stock::text full;
		const shelf_model* model = nullptr;
		uint64_t stamp = 0;
		bool failed = false;
		stock::text problem;
		ragdoll_plan plan;

	};

	struct ragdoll_body {

		stock::vector3 position;
		stock::quaternion rotation;
		stock::vector3 velocity;
		stock::vector3 spin;

	};

	struct ragdoll_state {

		stock::vector3 block;
		stock::list < ragdoll_body > bodies;
		stock::list < float > impulses;

	};

	struct reaction_joint {

		int32_t joint = -1;
		stock::vector3 turn;
		stock::vector3 spin;

	};

	bool ragdolls_plan_make ( const shelf_model& model, float mass, ragdoll_plan& out );

	float ragdolls_sole ( const shelf_model& model );

	bool ragdolls_upright ( const shelf_model& model, int32_t joint, float& low, float& high );

	void ragdolls_stand ( const shelf_model& model, float sole, ragdoll_part& part );

	void ragdolls_plan_finish ( const shelf_model& model, ragdoll_plan& plan );

	bool ragdolls_read ( const char* letters, int32_t size, const shelf_model& model, ragdoll_plan& out, stock::text& why );

	void ragdolls_write ( const ragdoll_plan& plan, const shelf_model& model, stock::text& out );

	stock::transform ragdolls_frame ( const ragdoll_part& part );

	stock::transform ragdolls_joint_world ( const ragdoll_part& part, const ragdoll_body& body );

	void ragdolls_start ( const shelf_model& model, const ragdoll_plan& plan, const pose& posed, const stock::transform& body, stock::vector3 block, ragdoll_state& out );

	void ragdolls_build ( physics::space& space, const ragdoll_plan& plan, const ragdoll_state& state, int32_t frame, uint32_t layer, uint64_t key, stock::list < int32_t >& bodies, stock::list < int32_t >& joints );

	void ragdolls_take ( physics::space& space, const stock::list < int32_t >& bodies, const stock::list < int32_t >& joints, ragdoll_state& state );

	stock::list < float* > ragdolls_impulses ( physics::joint& one );

	void ragdolls_pose ( const shelf_model& model, const ragdoll_plan& plan, const ragdoll_state& state, const stock::transform& body, pose& posed );

	void ragdolls_state_write ( const ragdoll_state& state, stock::list < uint8_t >& out );

	bool ragdolls_state_read ( const uint8_t* bytes, int32_t size, int32_t parts, ragdoll_state& out );

	int32_t ragdolls_part_near ( const ragdoll_plan& plan, const ragdoll_state& state, stock::vector3 point );

	void ragdolls_react_hit ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint, stock::vector3 point, stock::vector3 push, float strength, stock::list < reaction_joint >& state );

	void ragdolls_react_step ( stock::list < reaction_joint >& state, float stiffness, float damping, float step );

	void ragdolls_react_apply ( const skeleton& bones, const stock::list < reaction_joint >& state, pose& posed );

	void ragdolls_react_write ( const stock::list < reaction_joint >& state, stock::list < uint8_t >& out );

	bool ragdolls_react_read ( const uint8_t* bytes, int32_t size, stock::list < reaction_joint >& out );

}