#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "os/window/monitor_hdr/monitor_hdr.h"

#define DISPLAY_RANGES 3

namespace workshop {

	void display_register ( action_registry& registry );

	bool display_hdr ( action_context& at, const action_values& given, action_result& out );

	const char* display_range_word ( int32_t range );

	stock::text display_hdr_said ( const os::monitor_hdr& facts, bool known, int32_t wanted, int32_t shown );

}