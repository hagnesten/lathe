#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define TUTORING_FOLDER "tutorials"
#define TUTORING_KIND "tutorial"
#define TUTORING_BUILT_IN "first_scene"

namespace workshop {

	struct tutorial_step {

		stock::text view;
		stock::text waits;
		stock::text words;

	};

	struct tutorial {

		stock::text name;
		stock::text title;
		stock::list < tutorial_step > steps;

	};

	struct tutoring_state {

		bool active = false;
		bool finished = false;
		tutorial running;
		int32_t at = 0;
		int32_t shown = -1;

	};

	bool tutoring_parse ( const char* letters, int32_t size, const char* name, tutorial& out );

	const char* tutoring_built_in ( );

	void tutoring_list ( const action_context& at, stock::list < tutorial >& out );

	bool tutoring_find ( const action_context& at, const stock::text& name, tutorial& out );

	void tutoring_heard ( tutoring_state& state, const stock::text& action );

	void tutoring_register ( action_registry& registry );

	bool tutoring_start ( action_context& at, const action_values& given, action_result& out );

	bool tutoring_skip ( action_context& at, const action_values& given, action_result& out );

	bool tutoring_stop ( action_context& at, const action_values& given, action_result& out );

	bool tutoring_tutorials ( action_context& at, const action_values& given, action_result& out );

}