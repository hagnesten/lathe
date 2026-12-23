#pragma once

#include "stock/essentials/integers/integers.h"
#include "input/fingers/fingers.h"
#include "os/window/window_events/window_events.h"
#include "sdk/lathe/lathe.h"

#define HANDLING_MOUSE 0xFFFFFFFFu
#define HANDLING_LEAVES 3

namespace play {

	struct play_state;

	struct handling_state {

		input::finger_state fingers;
		os::contact pen;
		bool pen_here = false;
		bool touched = false;
		bool leads = false;
		uint32_t leader = 0;
		int32_t leaving = 0;

	};

	bool handling_event ( play_state& state, const os::event& got, bool leads, input::device_frame& held );

	bool handling_mouse ( play_state& state, const os::event& got, input::device_frame& held );

	void handling_land ( play_state& state, const os::contact& what, int64_t at, input::device_frame& held );

	void handling_lead ( play_state& state, const os::event& got );

	void handling_settle ( play_state& state, int64_t now, input::device_frame& held );

	void handling_drop ( play_state& state, int64_t now, input::device_frame& held );

	void handling_show ( play_state& state );

	void handling_screen ( void* given, lathe::screen_look& out );

}