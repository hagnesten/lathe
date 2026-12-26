#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"

#define AIMING_LINES_MOST 4096
#define AIMING_WORDS_MOST 256

namespace workshop {

	struct aim_line {

		double from [ 3 ] = { 0.0, 0.0, 0.0 };
		double to [ 3 ] = { 0.0, 0.0, 0.0 };
		float ink [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	};

	struct aim_words {

		double at [ 3 ] = { 0.0, 0.0, 0.0 };
		stock::text said;

	};

	struct aim_state {

		stock::text tool;
		bool dragging = false;
		stock::list < aim_line > lines;
		stock::list < aim_words > words;

	};

	void aiming_drop ( aim_state& state );

	bool aiming_hold ( action_context& at, const action_values& given, action_result& out );

}