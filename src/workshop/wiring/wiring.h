#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "world/world/world.h"
#include "workshop/actions/actions.h"
#include "workshop/figures/figures.h"
#include "animation/skeletal/wiring/wiring.h"

#define RIG_DRAG_NONE 0
#define RIG_DRAG_MOVE 1
#define RIG_DRAG_WIRE 2
#define RIG_DRAG_PAN 3

namespace workshop {

	struct wiring_sheet {

		stock::text path;
		uint64_t followed = 0;
		int32_t node = -1;
		int32_t control = -1;
		int32_t grip = -1;
		float pan [ 2 ] = { 0.0f, 0.0f };
		int32_t drag = RIG_DRAG_NONE;
		int32_t drag_from = 0;
		int32_t drag_index = -1;
		float drag_x = 0.0f;
		float drag_y = 0.0f;

	};

	struct wiring_edit {

		stock::text path;
		stock::text before;
		animation::wiring made;

	};

	void wiring_register ( action_registry& registry );

	void wiring_still ( world::world& in, const shown_figure& shown, stock::list < uint64_t >& posed );

	bool wiring_load ( const char* path, wiring_edit& out, stock::text& why );

	bool wiring_store ( action_context& at, wiring_edit& edit, const char* title, action_result& out );

	int32_t wiring_node_pick ( const wiring_edit& edit, const char* name, action_result& out );

	int32_t wiring_control_pick ( const wiring_edit& edit, const char* name, action_result& out );

	bool wiring_rename ( const wiring_edit& edit, const action_values& given, stock::text& name, action_result& out );

	bool wiring_control_values ( const action_values& given, animation::wiring_control& into, action_result& out );

	void wiring_node_values ( const action_values& given, animation::wiring_node& into );

	bool wiring_input_values ( wiring_edit& edit, const action_values& given, int32_t& node, action_result& out );

	bool wiring_numbers ( const char* typed, animation::wiring_input& out );

	bool wiring_create ( action_context& at, const action_values& given, action_result& out );

	bool wiring_control_add ( action_context& at, const action_values& given, action_result& out );

	bool wiring_control_set ( action_context& at, const action_values& given, action_result& out );

	bool wiring_control_remove ( action_context& at, const action_values& given, action_result& out );

	bool wiring_node_add ( action_context& at, const action_values& given, action_result& out );

	bool wiring_node_set ( action_context& at, const action_values& given, action_result& out );

	bool wiring_node_remove ( action_context& at, const action_values& given, action_result& out );

	bool wiring_show ( action_context& at, const action_values& given, action_result& out );

	bool wiring_pose_set ( action_context& at, const action_values& given, action_result& out );

}