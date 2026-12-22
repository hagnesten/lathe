#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "animation/clips/clips.h"
#include "world/world/world.h"

#define TAKES_NAME "Take"
#define TAKES_RATE 30.0
#define TAKES_RATE_MOST 240.0
#define TAKES_THIN 0.002f
#define TAKES_THIN_LEAST 0.00001f
#define TAKES_THIN_PLACE 0.002f
#define TAKES_THIN_TURN 0.004f
#define TAKES_CLOSE 0.0001

namespace workshop {

	struct action_registry;

	struct action_context;

	struct action_values;

	struct action_result;

	struct document;

	struct take_field {

		stock::text name;
		bool going = true;

	};

	struct take_channel {

		uint64_t id = 0;
		int32_t field = 0;
		uint32_t target = CLIPS_SELF;
		uint32_t channel = 0;

	};

	struct play_take {

		uint64_t id = 0;
		stock::text name;
		animation::clip_data data;
		stock::list < take_field > fields;
		stock::list < take_channel > channels;
		int64_t began = 0;
		int64_t last = -1;

	};

	void takes_register ( action_registry& registry );

	bool takes_take ( action_context& at, const action_values& given, action_result& out );

	int32_t takes_find ( const stock::list < play_take >& takes, uint64_t id );

	bool takes_going ( const stock::list < play_take >& takes, uint64_t id, const char* field );

	bool takes_add ( play_take& into, const world::world& authored, world::entity one, int32_t field, stock::text& why );

	int32_t takes_add_below ( play_take& into, const world::world& authored, world::entity one, int32_t field, int32_t depth );

	double takes_step ( const world::world& in );

	void takes_tick ( stock::list < play_take >& takes, const world::world& in, int64_t ticks );

	void takes_sample ( play_take& into, const world::world& in, int64_t frame );

	void takes_back ( play_take& into, int64_t frame );

	void takes_nearest ( const float* last, float* turn );

	int32_t takes_thin ( animation::clip_track& track, float tolerance );

	float takes_tolerance ( const world::type_registry& types, const animation::clip_data& data, const animation::clip_track& track );

	bool takes_turning ( const play_take& of, const world::type_registry& types, const animation::clip_track& track );

	void takes_drop_still ( play_take& of, const world::world& authored );

	int32_t takes_apply ( document& doc, stock::list < play_take >& takes, const char* actor, uint64_t& clip );

}