#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "models/model/model.h"

#define SKELETONS_JOINTS_MOST 1024
#define SKELETONS_DEPTH_MOST 64
#define SKELETONS_TRANSFORM_BYTES 40

static_assert ( sizeof ( stock::transform ) == SKELETONS_TRANSFORM_BYTES );

namespace animation {

	struct skeleton_joint {

		stock::text name;
		int32_t parent = -1;
		stock::transform rest;
		int32_t weights = 0;
		int32_t weight_first = -1;

	};

	struct skeleton_morph {

		stock::text name;
		uint32_t key = 0;
		float rest = 0.0f;

	};

	struct skeleton {

		stock::list < skeleton_joint > joints;
		stock::list < skeleton_morph > morphs;
		stock::list < int32_t > order;
		stock::list < int32_t > skinned;
		int32_t weight_count = 0;
		int32_t root = -1;

	};

	struct pose {

		stock::list < stock::transform > locals;
		stock::list < float > weights;

	};

	bool skeletons_make ( const models::model& from, skeleton& out, stock::text& why );

	bool skeletons_order ( skeleton& of, stock::text& why );

	void skeletons_morphs ( const models::model_node& node, stock::list < skeleton_morph >& out );

	int32_t skeletons_morph_find ( const skeleton& of, uint32_t key );

	int32_t skeletons_find ( const skeleton& of, const char* name );

	void skeletons_rest ( const skeleton& of, pose& out );

	bool skeletons_fits ( const skeleton& of, const pose& at );

	void skeletons_worlds ( const skeleton& of, const pose& at, stock::list < stock::matrix4 >& out );

	void skeletons_places ( const skeleton& of, const pose& at, stock::list < stock::transform >& out );

	int32_t skeletons_depth ( const skeleton& of, int32_t joint );

	bool skeletons_above ( const skeleton& of, int32_t upper, int32_t lower );

	void skeletons_pose_write ( const pose& from, stock::list < uint8_t >& out );

	void skeletons_pose_write ( const pose& from, uint8_t* out );

	bool skeletons_pose_read ( const uint8_t* bytes, int32_t size, int32_t joints, int32_t weights, pose& out );

	uint64_t skeletons_pose_hash ( const pose& of );

}