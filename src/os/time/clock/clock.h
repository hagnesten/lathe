#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	int64_t clock_now ( );

	int64_t calendar_now ( );

	void clock_rest ( int64_t nanoseconds );

}