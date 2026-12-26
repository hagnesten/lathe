#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "models/tds/tds.h"

#define TDS_RATE 30.0f
#define TDS_KEYS_MOST 65536
#define TDS_NODES_MOST 16384
#define TDS_STEPS_MOST 1024
#define TDS_LOOKS_MOST 4096
#define TDS_ANGLE_MOST 10000.0f
#define TDS_SIZE_LEAST 0.0001f
#define TDS_NO_PARENT 65535
#define TDS_SEGMENT 0xB008
#define TDS_NODE_OBJECT 0xB002
#define TDS_NODE_CAMERA 0xB003
#define TDS_NODE_CAMERA_TARGET 0xB004
#define TDS_NODE_LIGHT 0xB005
#define TDS_NODE_SPOT_TARGET 0xB006
#define TDS_NODE_SPOT 0xB007
#define TDS_NODE_HEAD 0xB010
#define TDS_NODE_INSTANCE 0xB011
#define TDS_NODE_PIVOT 0xB013
#define TDS_NODE_ID 0xB030
#define TDS_TRACK_MOVE 0xB020
#define TDS_TRACK_TURN 0xB021
#define TDS_TRACK_SIZE 0xB022
#define TDS_TRACK_ROLL 0xB024
#define TDS_KEY_TENSION 1
#define TDS_KEY_CONTINUITY 2
#define TDS_KEY_BIAS 4
#define TDS_KEY_PARTS 5
#define TDS_LENS_HALF 18.0f

namespace models {

	stock::vector3 tds_turned ( stock::vector3 from );

	void tds_moves_read ( tds_reading& state, const tds_chunk& holder );

	void tds_moves_node ( tds_reading& state, const tds_chunk& holder );

	void tds_moves_track ( tds_reading& state, const tds_chunk& holder, int32_t parts, stock::list < tds_key >& out );

	void tds_moves_turns ( stock::list < tds_key >& keys );

	void tds_moves_channel ( const tds_reading& state, const stock::list < tds_key >& keys, int32_t path, model_channel& out );

	stock::vector3 tds_moves_at ( const tds_reading& state, const stock::list < tds_key >& keys, stock::vector3 fallback, float time );

	const tds_node* tds_moves_target ( const tds_reading& state, const tds_node& of );

	const tds_fixture* tds_moves_fixture ( const tds_reading& state, const tds_node& of );

	stock::quaternion tds_moves_look ( stock::vector3 from, stock::vector3 to, float roll );

	void tds_moves_fixture_node ( const tds_reading& state, const tds_node& from, const tds_fixture& fixture, int32_t place, model_node& node, model_clip& clip );

	void tds_moves_build ( tds_reading& state, model& out );

	void tds_moves_fixtures ( tds_reading& state, model& out );

	void tds_moves_fixture_put ( const tds_fixture& fixture, int32_t node, model& out );

	bool tds_moves_undo ( const tds_node& node, const tds_mesh& mesh, stock::matrix4& out );

}