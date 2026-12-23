#pragma once

#include "stock/essentials/integers/integers.h"

#define CLOCK_SPIN 600000ll
#define CLOCK_TIMER_HIGH_RESOLUTION 0x00000002u
#define CLOCK_TIMER_ACCESS 0x001F0003u
#define CLOCK_FOREVER 0xFFFFFFFFu
#define CLOCK_ZONE_FAILED 0xFFFFFFFFu
#define CLOCK_ZONE_STANDARD 1u
#define CLOCK_ZONE_DAYLIGHT 2u
#define CLOCK_ZONE_HEADER 44

namespace os {

	int64_t clock_now ( );

	int64_t calendar_now ( );

	int64_t calendar_offset ( );

	int64_t clock_zone_offset ( const uint8_t* bytes, int64_t size, int64_t seconds );

	void clock_rest ( int64_t nanoseconds );

	void clock_rest_until ( int64_t deadline );

#if defined ( _WIN32 )

	int64_t clock_from_count ( int64_t count );

#endif

}