#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "animation/skeletal/machines/machines.h"

#define MACHINING_DRAG_NONE 0
#define MACHINING_DRAG_MOVE 1
#define MACHINING_DRAG_LINK 2
#define MACHINING_DRAG_PAN 3
#define MACHINING_DRAG_POINT 4
#define MACHINING_DRAG_PROBE 5
#define MACHINING_DRAG_EDGE 6

namespace workshop {

	struct machine_edit {

		stock::text path;
		stock::text before;
		animation::machine made;
		int32_t layer = 0;

	};

	struct machine_sheet {

		stock::text path;
		uint64_t followed = 0;
		int32_t layer = 0;
		int32_t state = -1;
		int32_t transition = -1;
		float pan [ 2 ] = { 0.0f, 0.0f };
		int32_t drag = MACHINING_DRAG_NONE;
		int32_t drag_state = -1;
		float drag_x = 0.0f;
		float drag_y = 0.0f;
		bool spread = false;
		bool gestures = false;
		int32_t gesture = -1;
		int32_t section = -1;
		bool poses = false;
		stock::text pose;
		float edge = 0.0f;
		int32_t point = -1;
		bool probed = false;
		float probe [ 2 ] = { 0.0f, 0.0f };
		float range [ 4 ] = { 0.0f, 1.0f, 0.0f, 1.0f };

	};

	void machining_register ( action_registry& registry );

	bool machining_write ( const stock::text& path, const stock::text& text, stock::text& why );

	bool machining_load ( const char* path, machine_edit& out, stock::text& why );

	bool machining_open ( const action_values& given, machine_edit& out, action_result& result );

	bool machining_whole ( const char* path, machine_edit& out, stock::text& why );

	bool machining_layer_pick ( const action_values& given, machine_edit& edit, action_result& out );

	bool machining_store ( action_context& at, machine_edit& edit, const char* title, action_result& out );

	bool machining_given ( const action_values& given, const char* name );

	int32_t machining_state ( const machine_edit& edit, const char* name, action_result& out );

	bool machining_parameter ( const animation::machine& made, const char* name, int32_t& found, action_result& out );

	bool machining_conditions ( const animation::machine& made, const char* when, stock::list < animation::machine_condition >& out, stock::text& why );

	void machining_conditions_write ( const animation::machine& made, const stock::list < animation::machine_condition >& from, stock::writer& out );

	void machining_condition_write ( const animation::machine& made, const animation::machine_condition& from, stock::writer& out );

	bool machining_name_free ( const stock::text& holder, const char* kind, const char* name, bool taken, action_result& out );

	bool machining_uses ( const animation::machine& made, int32_t parameter );

	void machining_shift ( int32_t& reference, int32_t removed );

	bool machining_reads ( const stock::list < animation::machine_condition >& conditions, int32_t parameter );

	bool machining_state_add ( action_context& at, const action_values& given, action_result& out );

	bool machining_state_set ( action_context& at, const action_values& given, action_result& out );

	bool machining_state_remove ( action_context& at, const action_values& given, action_result& out );

	bool machining_start ( action_context& at, const action_values& given, action_result& out );

	bool machining_blends ( const animation::machine_state& state, action_result& out );

	bool machining_point_add ( action_context& at, const action_values& given, action_result& out );

	bool machining_point_set ( action_context& at, const action_values& given, action_result& out );

	bool machining_point_remove ( action_context& at, const action_values& given, action_result& out );

	bool machining_value ( action_context& at, const action_values& given, action_result& out );

	bool machining_transition_add ( action_context& at, const action_values& given, action_result& out );

	bool machining_transition_set ( action_context& at, const action_values& given, action_result& out );

	bool machining_transition_remove ( action_context& at, const action_values& given, action_result& out );

	bool machining_transition_values ( const machine_edit& edit, const action_values& given, animation::machine_transition& into, action_result& out );

	bool machining_parameter_add ( action_context& at, const action_values& given, action_result& out );

	bool machining_parameter_set ( action_context& at, const action_values& given, action_result& out );

	bool machining_parameter_remove ( action_context& at, const action_values& given, action_result& out );

	bool machining_layer_add ( action_context& at, const action_values& given, action_result& out );

	bool machining_layer_set ( action_context& at, const action_values& given, action_result& out );

	void machining_mask ( const action_values& given, stock::list < stock::text >& into );

	bool machining_layer_values ( const machine_edit& edit, const action_values& given, animation::machine_layer& into, action_result& out );

	bool machining_layer_remove ( action_context& at, const action_values& given, action_result& out );

	stock::list < animation::machine_event >& machining_events ( machine_edit& edit, const action_values& given );

	bool machining_event_find ( const action_values& given, machine_edit& edit, int32_t& index, action_result& out );

	bool machining_event_add ( action_context& at, const action_values& given, action_result& out );

	bool machining_event_set ( action_context& at, const action_values& given, action_result& out );

	bool machining_event_remove ( action_context& at, const action_values& given, action_result& out );

	bool machining_clip_swap ( action_context& at, const action_values& given, action_result& out );

	void machining_drop ( stock::list < animation::machine_event >& from, const stock::text& clip );

	void machining_carry ( const stock::list < animation::machine_event >& from, const char* clip, const char* to, float stretch, stock::list < animation::machine_event >& into );

	bool machining_edit ( action_context& at, const action_values& given, action_result& out );

}