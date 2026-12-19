#pragma once

#include "stock/essentials/integers/integers.h"
#include "input/actions/actions.h"
#include "input/stamps/stamps.h"
#include "sdk/lathe/lathe.h"

namespace input {

	void moments_fill ( const action_map& map, const change_log& log, lathe::input& out );

	bool moments_bound ( const binding& bound, const device_change& one );

	float moments_fraction ( int64_t time, int64_t start, int64_t length );

}