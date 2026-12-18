#pragma once

#include "base/types/types.h"

namespace host {

	int64_t clock_now ( );

	int64_t calendar_now ( );

	void clock_rest ( int64_t nanoseconds );

}