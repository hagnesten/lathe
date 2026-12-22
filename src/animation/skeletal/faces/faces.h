#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/formats/json/json.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/transforms/transforms.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "animation/skeletal/skeletons/skeletons.h"

#define FACES_ROWS_MOST 512
#define FACES_SOURCES_MOST 16
#define FACES_VALUE_MOST 100000.0f
#define FACES_WEIGHT_MOVES 0.01f
#define FACES_TURN_MOVES 0.5f
#define FACES_MOVE_MOVES 0.0005f
#define FACES_TURN_REACH 90.0f
#define FACES_MOVE_REACH 1.0f
#define FACES_JAW_OPEN 16.0f

namespace animation {

	enum class face_channel : int32_t {

		WEIGHT,
		TURN_X,
		TURN_Y,
		TURN_Z,
		MOVE_X,
		MOVE_Y,
		MOVE_Z,
		COUNT

	};

	struct face_control {

		stock::text name;
		face_channel channel = face_channel::WEIGHT;
		int32_t at = -1;

	};

	struct face_source {

		face_control of;
		float low = 0.0f;
		float high = 1.0f;
		float least = 0.0f;
		float most = 1.0f;

	};

	struct face_row {

		face_control to;
		stock::list < face_source > from;

	};

	struct face_map {

		stock::text path;
		stock::list < face_row > rows;

	};

	struct face_reach {

		face_control of;
		float low = 0.0f;
		float high = 0.0f;

	};

	struct face_joint {

		int32_t at = -1;
		stock::vector3 turn;
		stock::vector3 move;

	};

	struct face_plan {

		const skeleton* from = nullptr;
		const skeleton* to = nullptr;
		face_map map;
		stock::list < stock::transform > from_rest;
		stock::list < stock::transform > to_rest;
		stock::list < int32_t > joints;

	};

	const char* faces_channel_name ( face_channel channel );

	const char* faces_channel_title ( face_channel channel );

	bool faces_channel_find ( const char* name, face_channel& out );

	bool faces_turns ( face_channel channel );

	int32_t faces_axis ( face_channel channel );

	bool faces_same ( const face_control& a, const face_control& b );

	int32_t faces_find ( const stock::list < face_map >& in, const char* path );

	int32_t faces_row_find ( const face_map& in, const face_control& to );

	int32_t faces_source_find ( const face_row& in, const face_control& of );

	bool faces_read ( const stock::json_document& json, int32_t node, stock::list < face_map >& out, stock::text& why );

	bool faces_read_control ( const stock::json_document& json, int32_t node, const char* member, face_control& out );

	bool faces_read_row ( const stock::json_document& json, int32_t node, face_row& out );

	void faces_write ( const stock::list < face_map >& from, stock::json_writer& to );

	stock::list < stock::text > faces_words ( const stock::text& name );

	bool faces_alike ( const stock::text& a, const stock::text& b );

	bool faces_opens_jaw ( const stock::text& name );

	bool faces_is_jaw ( const stock::text& name );

	bool faces_bind_control ( face_control& of, const skeleton& bones, const char* whose, stock::text& why );

	bool faces_plan ( const face_map& map, const skeleton& from, const skeleton& to, face_plan& out, stock::text& why );

	stock::transform faces_above ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t joint );

	stock::vector3 faces_turned ( const skeleton& bones, const stock::transform& above, int32_t joint, stock::quaternion local );

	stock::vector3 faces_moved ( const skeleton& bones, const stock::transform& above, int32_t joint, stock::vector3 local );

	float faces_part ( const stock::vector3& of, int32_t axis );

	float faces_value ( const face_plan& plan, const pose& from, const face_control& of );

	float faces_mapped ( const face_source& by, float value );

	void faces_lay ( const face_plan& plan, const pose& from, pose& into );

	stock::list < int32_t > faces_joints ( const skeleton& bones, int32_t head );

	void faces_reaches ( const skeleton& bones, int32_t head, const stock::list < models::model_clip >& clips, stock::list < face_reach >& out );

	void faces_reach_weights ( const skeleton& bones, const models::model_channel& channel, stock::list < face_reach >& weights );

	void faces_reach_joint ( const skeleton& bones, const stock::transform& above, const models::model_channel& channel, face_reach* joint );

	void faces_reach_add ( face_reach& into, float value );

	void faces_fill ( const stock::list < face_reach >& from, const skeleton& to, int32_t head, face_map& out );

	void faces_fill_row ( const face_control& to, const face_reach& from, float low, float high, float least, float most, face_map& out );

}