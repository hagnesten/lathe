#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"
#include "models/usd/scene/scene.h"

#define MOTION_TURN_STEP 45.0
#define MOTION_KEYS_MOST 1048576
#define MOTION_PIECES_MOST 256.0

namespace models {

	struct motion_span {

		double start = 0.0;
		double end = 0.0;
		bool any = false;

	};

	void motion_stretch ( motion_span& span, const stock::list < double >& times );

	int32_t motion_source ( const usd_scene& in, int32_t prim );

	void motion_keys ( const motion_span& span, stock::list < double >& times );

	void motion_node_times ( const usd_scene& in, const stage_prim& prim, stock::list < double >& out );

	void motion_push ( model_channel* channels, const stock::matrix4& local, float time );

	void motion_add ( model_channel* channels, model_clip& clip );

	bool motion_node ( usd_scene& in, const scene_placed& placed, const motion_span& span, const model& made, model_clip& clip, stock::text& why );

	void motion_joint_times ( const usd_scene& in, int32_t source, stock::list < double >& out );

	bool motion_joints ( usd_scene& in, const scene_placed& placed, int32_t source, const motion_span& span, const model& made, model_clip& clip, stock::text& why );

	bool motion_shapes ( usd_scene& in, const scene_placed& placed, int32_t source, bool rests, const motion_span& span, model& made, model_clip& clip, stock::text& why );

	int32_t motion_nearness ( const stock::text& a, const stock::text& b );

	void motion_wearers ( const usd_scene& in, int32_t source, stock::list < int32_t >& out );

	bool motion_spares ( usd_scene& in, const stock::list < int32_t >& bound, model& out, stock::text& why );

	bool motion_clips ( usd_scene& in, model& out, stock::text& why );

}