#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/keyframes/keyframes.h"

#define RESTING_PLAYED "the clip in the Animation view plays this value; turn on Record to key it"

namespace workshop {

	struct part_value {

		stock::text field;
		float value = 0.0f;

	};

	bool resting_settle ( action_context& at );

	void resting_keep ( action_context& at, world::entity animator, const animation::clip_data& data );

	void resting_take ( action_context& at, world::entity animator, const animation::clip_data& data );

	void resting_posed ( action_context& at );

	bool resting_shown ( const action_context& at, uint64_t id, const animation::field_place& place, float& out );

	void resting_resume ( action_context& at );

	bool resting_played ( const action_context& at, uint64_t id, const char* field );

	bool resting_solid ( const world::world& in, world::entity one );

	void resting_parts ( const world::world& in, world::entity one, const char* field, stock::list < part_value >& out );

	void resting_changed ( const stock::list < part_value >& before, stock::list < part_value >& after );

	bool resting_channel ( const world::world& in, world::entity one, uint32_t target, const char* field, animation::clip_data& data, uint32_t& out );

	bool resting_recording ( const action_context& at, uint64_t id );

	bool resting_key ( action_context& at, uint64_t id, const stock::list < part_value >& parts, stock::text& why );

	bool resting_set ( action_context& at, uint64_t id, const char* field, const char* values, stock::text& said );

	bool resting_drag ( action_context& at, uint64_t id, const char* field, const char* beside, stock::text& said );

}