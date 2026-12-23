#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "input/devices/devices.h"

#define SENSING_KEPT 16
#define SENSING_RUN 200000000ll
#define SENSING_FAMILIES 7

namespace workshop {

	struct sensing_sheet {

		bool on = false;
		int64_t now = 0;
		input::device_frame seen;
		stock::list < input::device_change > recent;

	};

	extern constinit const char* const sensing_families [ SENSING_FAMILIES ];

	void sensing_take ( sensing_sheet& sheet, int64_t now );

	bool sensing_same ( const input::device_change& a, const input::device_change& b );

	stock::text sensing_change ( const input::device_change& one );

	stock::text sensing_keyboard ( const input::device_state& of );

	stock::text sensing_buttons ( const os::pad_state& of );

	stock::text sensing_axes ( const os::pad_state& of );

	stock::text sensing_battery ( const os::pad_state& of );

}