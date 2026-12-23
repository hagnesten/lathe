#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "input/devices/devices.h"
#include "os/devices/pads/pad_reader/pad_reader.h"
#include "sdk/lathe/lathe.h"

#define GRIPPING_SHAKES_MOST 32
#define GRIPPING_LONGEST 60.0f
#define GRIPPING_KEPT 500000000ll
#define GRIPPING_STEP 0.02f

namespace play {

	struct play_state;

	struct pad_shaking {

		lathe::pad_shake how;
		int64_t from = 0;

	};

	struct pad_shaken {

		float low = 0.0f;
		float high = 0.0f;
		int64_t sent = 0;

	};

	struct gripping_state {

		stock::list < pad_shaking > shakes;
		pad_shaken pads [ DEVICES_PADS ];
		os::pad_dress wanted [ DEVICES_PADS ];
		os::pad_family families [ DEVICES_PADS ] = { };
		input::device_state held;

	};

	void gripping_context ( void* given, const char* name, bool on );

	bool gripping_read ( void* given, const char* action, int32_t player, lathe::control& out );

	int32_t gripping_seat ( void* given, int32_t player, bool leave );

	void gripping_shown ( play_state& state );

	void gripping_ask ( void* given, const lathe::pad_shake& one );

	bool gripping_down ( void* given, const char* name, bool mouse );

	bool gripping_pad ( void* given, int32_t pad, lathe::pad_look& out );

	void gripping_light ( void* given, const lathe::vector3& color, int32_t pad );

	void gripping_trigger ( void* given, const lathe::pad_trigger& one );

	void gripping_force ( void* given, const lathe::pad_force& one );

	void gripping_start ( gripping_state& of );

	void gripping_shake ( gripping_state& of, const lathe::pad_shake& one, int64_t now );

	pad_shaken gripping_level ( const gripping_state& of, int32_t pad, int64_t now );

	bool gripping_due ( gripping_state& of, int32_t pad, bool quiet, int64_t now );

	float gripping_share ( float value );

	void gripping_send ( gripping_state& of, os::pad_reader& pads, const input::device_frame& held, bool quiet, int64_t now );

}