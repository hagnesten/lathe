#pragma once

#include "stock/essentials/integers/integers.h"
#include "input/actions/actions.h"
#include "input/devices/devices.h"

#define SEATING_NOBODY -1
#define SEATING_HELD -2
#define SEATING_KEYBOARD 0

namespace input {

	struct seating {

		int32_t devices [ LATHE_LOCAL_PLAYERS ] = { SEATING_NOBODY, SEATING_NOBODY, SEATING_NOBODY, SEATING_NOBODY };
		action_player others [ LATHE_LOCAL_PLAYERS - 1 ];

	};

	void seating_start ( seating& of, const action_map& map );

	void seating_join ( seating& of, int32_t most, const change_log& log );

	int32_t seating_player ( const seating& of, int32_t device );

	int32_t seating_device ( const device_change& one );

	int32_t seating_pad ( const seating& of, int32_t player );

	void seating_frame ( const device_frame& now, int32_t device, device_frame& out );

}