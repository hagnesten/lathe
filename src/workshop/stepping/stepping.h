#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/soft/tailoring/tailoring.h"
#include "play/draping/draping.h"
#include "play/forming/forming.h"
#include "workshop/actions/actions.h"

#define STEPPING_KEPT 4096

namespace workshop {

	struct stepping_edit {

		uint64_t id = 0;
		bool cloth = false;
		play::drape_soft what;
		play::forming_cloth made;
		stock::list < physics::tailor_step > steps;

	};

	struct stepping_dot {

		float x = 0.0f;
		float y = 0.0f;
		float share = 0.0f;
		bool held = false;

	};

	struct stepping_map {

		stock::list < stepping_dot > dots;
		float wide = 1.0f;
		float tall = 1.0f;
		float back [ 4 ] = { };
		float edge [ 4 ] = { };
		float plain [ 4 ] = { };
		float lit [ 4 ] = { };
		float held [ 4 ] = { };

	};

	enum class stepping_page : uint8_t {

		STEPS,
		PART,
		MAP

	};

	struct stepping_sheet {

		int32_t step = -1;
		bool trying = false;
		stepping_page page = stepping_page::STEPS;
		physics::tailor_step tried;
		physics::tailor_step draft;
		stepping_map map;

	};

	void stepping_register ( action_registry& registry );

	bool stepping_look_up ( const world::world& in, world::entity one, stepping_edit& out );

	bool stepping_make ( stepping_edit& edit, stock::text& why );

	bool stepping_open ( action_context& at, const action_values& given, stepping_edit& out, action_result& result );

	bool stepping_store ( action_context& at, stepping_edit& edit, action_result& out );

	bool stepping_given ( const action_values& given, physics::tailor_step& into, action_result& out );

	bool stepping_index ( const stepping_edit& edit, const action_values& given, int32_t& index, action_result& out );

	int32_t stepping_reached ( const stepping_edit& edit, const physics::tailor_step& step );

	float stepping_mass ( const stepping_edit& edit );

	bool stepping_add ( action_context& at, const action_values& given, action_result& out );

	bool stepping_change ( action_context& at, const action_values& given, action_result& out );

	bool stepping_move ( action_context& at, const action_values& given, action_result& out );

	bool stepping_remove ( action_context& at, const action_values& given, action_result& out );

	bool stepping_clear ( action_context& at, const action_values& given, action_result& out );

	bool stepping_read ( action_context& at, const action_values& given, action_result& out );

	bool stepping_show ( action_context& at, const action_values& given, action_result& out );

}