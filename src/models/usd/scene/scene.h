#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/matrices/matrices.h"
#include "models/gathering/gathering.h"
#include "models/model/model.h"
#include "models/usd/stage/stage.h"

#define SCENE_NODES_MOST 65536
#define SCENE_UNIT 0.01
#define SCENE_SUN_ANGLE 0.53
#define SCENE_SUN_STRENGTH 50000.0
#define SCENE_PANEL_CONE 160.0f
#define SCENE_BLENDER_SUN 4.0

namespace models {

	struct scene_step {

		stock::text name;
		stock::text kind;
		bool back = false;

	};

	struct scene_placed {

		int32_t prim = -1;
		int32_t node = -1;
		int32_t first_joint = -1;
		int32_t shapes = 0;

	};

	struct scene_look {

		int32_t material = -1;
		stock::text uv;

	};

	struct usd_scene {

		stage from;
		gathering shape;
		stock::list < scene_look > looks;
		stock::list < scene_placed > placed;
		stock::list < uint8_t > shown;
		stock::matrix4 turn;
		stock::matrix4 turn_back;
		double unit = SCENE_UNIT;
		double rate = STAGE_RATE;
		double sun = 1.0;

	};

	void scene_settle ( usd_scene& in );

	stock::matrix4 scene_to_lathe ( const usd_scene& in, const stock::matrix4& local );

	stock::matrix4 scene_matrix ( const double* numbers );

	stock::text scene_name ( const usd_scene& in, const stage_prim& prim );

	bool scene_built ( const stock::text& type );

	void scene_steps ( const usd_scene& in, const stage_prim& prim, stock::list < scene_step >& out, bool& alone );

	stock::matrix4 scene_step_matrix ( const stock::text& kind, const usd_value& value );

	stock::matrix4 scene_local ( const usd_scene& in, const stage_prim& prim, const double* time );

	bool scene_node_add ( const stock::text& name, int32_t parent, const stock::matrix4& local, model& out, stock::text& why );

	bool scene_nodes ( usd_scene& in, int32_t prim, int32_t parent, int32_t depth, model& out, stock::text& why );

	bool scene_joints ( usd_scene& in, scene_placed& placed, model& out, stock::text& why );

	bool scene_copies ( usd_scene& in, int32_t prim, int32_t node, int32_t depth, model& out, stock::text& why );

	void scene_lamp ( const usd_scene& in, const stage_prim& prim, int32_t node, model& out );

	void scene_camera ( const usd_scene& in, const stage_prim& prim, int32_t node, model& out );

	stock::text scene_inherited ( const usd_scene& in, int32_t prim, const char* name );

}