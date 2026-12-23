#pragma once

#include "stock/essentials/integers/integers.h"
#include "physics/dynamics/space/space.h"

#define WAKING_MOVED 0.005f
#define WAKING_SETTLED 0.0025f
#define WAKING_PLACED 1
#define WAKING_KNOWN 2
#define WAKING_WAKE 4

namespace physics {

	bool waking_rests ( const body& one );

	float waking_gap ( space& in, const body& a, const body& b );

	int32_t waking_gap_before ( const space& in, int32_t first, float& gap );

	void waking_moved ( space& in );

	void waking_near ( space& in, int32_t index );

	void waking_watch ( space& in, int32_t a, int32_t b );

	void waking_unsettled ( space& in );

}