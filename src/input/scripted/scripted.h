#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "input/devices/devices.h"
#include "input/maps/maps.h"
#include "input/stamps/stamps.h"

#define SCRIPTED_VERSION 1
#define SCRIPTED_LONGEST 86400.0

namespace input {

	struct scripted_presses {

		stock::list < device_change > changes;
		int32_t next = 0;
		int64_t quit = 0;

	};

	bool scripted_read ( const char* letters, int32_t size, scripted_presses& out, stock::text& why );

	bool scripted_line ( map_reader& reader, scripted_presses& out );

	bool scripted_button ( map_reader& reader, device_change& made );

	bool scripted_seat ( map_reader& reader, int32_t& pad );

	void scripted_play ( scripted_presses& of, int64_t began, int64_t now, device_frame& into );

}