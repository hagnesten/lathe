#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "play/hearing/hearing.h"
#include "workshop/actions/actions.h"

#define TRYING_QUIET 3000000000ll

namespace workshop {

	struct trying_state {

		play::hearing_state hearing;
		stock::text path;
		int64_t ticked = 0;
		int64_t sounded = 0;

	};

	void trying_register ( action_registry& registry );

	bool trying_play ( action_context& at, const action_values& given, action_result& out );

	bool trying_say ( action_context& at, const action_values& given, action_result& out );

	bool trying_say_file ( const project& game, const lathe::sound_request& wish, const stock::text& named, action_result& out );

	bool trying_stop ( action_context& at, const action_values& given, action_result& out );

	bool trying_open ( trying_state& state, const stock::text& root, bool aloud );

	bool trying_plays ( const trying_state& state, const stock::text& path );

	double trying_second ( trying_state& state );

	void trying_follow ( trying_state& state, bool game );

}