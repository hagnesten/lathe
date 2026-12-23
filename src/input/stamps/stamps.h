#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/window/window_events/window_events.h"

#define STAMPS_MOST 512

namespace input {

	enum class change_kind : uint8_t {

		KEY,
		MOUSE,
		MOTION,
		PAD_BUTTON,
		PAD_AXIS,
		PAD_TURN,
		DRAG,
		GESTURE,
		GESTURE_AXIS,
		SCREEN_PRESS,
		SCREEN_AXIS

	};

	struct device_change {

		int64_t time = 0;
		change_kind kind = change_kind::KEY;
		int32_t code = 0;
		int32_t pad = 0;
		bool down = false;
		float dx = 0.0f;
		float dy = 0.0f;
		float before = 0.0f;
		float after = 0.0f;

	};

	struct change_log {

		device_change changes [ STAMPS_MOST ];
		int32_t count = 0;
		int32_t lost = 0;
		int64_t window_start = 0;
		int64_t window_length = 0;

	};

	bool stamps_note ( change_log& log, const os::event& got );

	void stamps_add ( change_log& log, const device_change& one );

	void stamps_make_room ( change_log& log );

	bool stamps_merge ( change_log& log, int32_t at );

	bool stamps_flows ( change_kind kind );

	void stamps_prune ( change_log& log, int64_t before );

	void stamps_window ( change_log& log, int64_t start, int64_t length );

}