#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "physics/breaking/cuts/cuts.h"
#include "play/breaking/breaking.h"
#include "workshop/actions/actions.h"

namespace workshop {

	struct chopping_edit {

		uint64_t id = 0;
		play::break_thing what;
		stock::list < physics::cut_step > steps;

	};

	struct chopping_sheet {

		int32_t piece = -1;
		int32_t other = -1;
		int32_t step = -1;
		float apart = 0.0f;
		bool revealing = false;
		bool barred = false;
		bool listing = false;
		bool knife = false;
		bool slicing = false;
		float from_x = 0.0f;
		float from_y = 0.0f;
		physics::cut_step draft;
		bool trying = false;
		physics::cut_step tried;

	};

	void chopping_register ( action_registry& registry );

	bool chopping_look_up ( const world::world& in, world::entity one, play::break_thing& out );

	bool chopping_open ( action_context& at, const action_values& given, chopping_edit& out, action_result& result );

	bool chopping_store ( action_context& at, chopping_edit& edit, action_result& out );

	bool chopping_step ( const action_values& given, physics::cut_step& into, action_result& out );

	bool chopping_vector ( const action_values& given, const char* name, stock::vector3& into, action_result& out );

	bool chopping_index ( const chopping_edit& edit, const action_values& given, int32_t& index, action_result& out );

	int32_t chopping_count ( const play::break_thing& of );

	void chopping_pick ( chopping_sheet& sheet, int32_t number, bool more );

	int32_t chopping_find ( const play::break_thing& of, int32_t number );

	bool chopping_add ( action_context& at, const action_values& given, action_result& out );

	bool chopping_change ( action_context& at, const action_values& given, action_result& out );

	bool chopping_remove ( action_context& at, const action_values& given, action_result& out );

	bool chopping_clear ( action_context& at, const action_values& given, action_result& out );

	bool chopping_read ( action_context& at, const action_values& given, action_result& out );

	bool chopping_show ( action_context& at, const action_values& given, action_result& out );

}