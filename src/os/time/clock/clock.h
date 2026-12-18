#pragma once

#include "stock/essentials/integers/integers.h"

#define CLOCK_SPIN 600000ll
#define CLOCK_TIMER_HIGH_RESOLUTION 0x00000002u
#define CLOCK_TIMER_ACCESS 0x001F0003u
#define CLOCK_FOREVER 0xFFFFFFFFu

namespace os {

	int64_t clock_now ( );

	int64_t calendar_now ( );

	void clock_rest ( int64_t nanoseconds );

	void clock_rest_until ( int64_t deadline );

}