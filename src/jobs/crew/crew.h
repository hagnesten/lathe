#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "jobs/pool/pool.h"

namespace jobs {

	struct crew_shared {

		stock::spin guard;
		pool* workers = nullptr;
		int32_t holders = 0;

	};

	extern crew_shared crew_now;

	pool* crew_hold ( );

	void crew_release ( pool*& held );

}