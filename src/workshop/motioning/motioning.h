#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/motions/motions.h"
#include "animation/skeletal/shelf/shelf.h"

#define MOTIONING_THIN_TURN 0.5
#define MOTIONING_THIN_PLACE 0.002

namespace workshop {

	struct motion_edit {

		const animation::shelf_model* model = nullptr;
		animation::motion_set set;
		stock::text path;
		stock::text before;
		stock::text name;
		uint64_t id = 0;
		int32_t source = -1;

	};

	struct motion_pick {

		int32_t joint = -1;
		int32_t channel = -1;

	};

	void motioning_register ( action_registry& registry );

	bool motioning_open ( action_context& at, const action_values& given, motion_edit& out, action_result& result );

	bool motioning_clip ( action_context& at, const action_values& given, motion_edit& out, action_result& result );

	bool motioning_store ( action_context& at, const motion_edit& edit, const char* title, action_result& out );

	void motioning_show ( action_context& at, const motion_edit& edit );

	animation::motion_clip& motioning_record ( motion_edit& edit );

	animation::motion_track& motioning_track ( motion_edit& edit, const motion_pick& on );

	void motioning_tidy ( motion_edit& edit );

	bool motioning_picks ( const motion_edit& edit, const action_values& given, stock::list < motion_pick >& out, action_result& result );

	bool motioning_joints ( const motion_edit& edit, const char* names, stock::list < int32_t >& out, action_result& result );

	bool motioning_channel ( const action_values& given, bool needed, int32_t& out, action_result& result );

	bool motioning_times ( const action_values& given, stock::list < float >& out, action_result& result );

	bool motioning_value ( const char* words, int32_t channel, float* out, action_result& result );

	void motioning_value_made ( int32_t channel, const float* shown, float* out );

	void motioning_value_shown ( int32_t channel, const float* value, float* out );

	void motioning_count ( int32_t keys, const char* what, action_result& out );

	bool motioning_key_set ( action_context& at, const action_values& given, action_result& out );

	bool motioning_key_delete ( action_context& at, const action_values& given, action_result& out );

	bool motioning_keys_move ( action_context& at, const action_values& given, action_result& out );

	bool motioning_keys_copy ( action_context& at, const action_values& given, action_result& out );

	bool motioning_curve_set ( action_context& at, const action_values& given, action_result& out );

	bool motioning_keys_thin ( action_context& at, const action_values& given, action_result& out );

	bool motioning_track_reset ( action_context& at, const action_values& given, action_result& out );

	bool motioning_clip_create ( action_context& at, const action_values& given, action_result& out );

	bool motioning_clip_cut ( const motion_edit& edit, const char* from, int32_t source, const action_values& given, animation::motion_clip& made, action_result& out );

	bool motioning_clip_length ( action_context& at, const action_values& given, action_result& out );

	bool motioning_clip_rename ( action_context& at, const action_values& given, action_result& out );

	bool motioning_clip_delete ( action_context& at, const action_values& given, action_result& out );

}