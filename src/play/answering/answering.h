#pragma once

#include "stock/essentials/integers/integers.h"
#include "input/devices/devices.h"
#include "play/session/session.h"

namespace play {

	bool answering_prepare ( play_state& state, const input::device_frame& held, lathe::input& given );

	void answering_run ( play_state& state );

	bool answering_begin ( play_state& state, const input::device_frame& held );

	void answering_end ( play_state& state );

}