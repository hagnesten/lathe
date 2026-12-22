#pragma once

#include "stock/essentials/integers/integers.h"

#define ARRIVALS_GAPS 64
#define ARRIVALS_HALF 10.0
#define ARRIVALS_MISSED 0.005

namespace net {

	struct arrivals {

		double shares [ ARRIVALS_GAPS ] = { };
		double total = 0.0;

	};

	void arrivals_take ( arrivals& of, int32_t gap, double step );

	int32_t arrivals_cover ( const arrivals& of );

}