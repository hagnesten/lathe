#pragma once

#include "stock/essentials/integers/integers.h"
#include "jobs/pool/pool.h"
#include "physics/dynamics/space/space.h"

#define NEARING_BODIES 16
#define NEARING_SHARE 4

namespace physics {

	void nearing_stray ( space& in, int32_t index );

	void nearing_follow ( space& in, jobs::pool* workers );

	void nearing_forget ( space& in );

	void nearing_look ( const space& in, int32_t index, step_hand& hand );

}