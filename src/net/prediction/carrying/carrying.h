#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sdk/lathe/lathe.h"

#define CARRYING_REMEMBERED 4096
#define CARRYING_WORDS ( CARRYING_REMEMBERED / 64 )
#define CARRYING_MOST 64
#define CARRYING_PARTS 65536.0f

namespace net {

	struct carried_change {

		lathe::input_event event;
		int64_t serial = 0;
		double seen = 0.0;

	};

	struct carried_presses {

		uint64_t taken [ CARRYING_WORDS ] = { };
		int64_t newest = -1;
		stock::list < carried_change > waiting;
		uint32_t kept = 0;
		int64_t kept_from = -1;
		stock::list < double > seen;

	};

	bool carrying_first ( carried_presses& of, int64_t serial );

	void carrying_add ( carried_presses& of, const lathe::input& late, int64_t serial, double view );

	bool carrying_give ( carried_presses& of, bool stamped, int64_t serial, lathe::input& into );

	double carrying_seen ( const carried_presses& of, double part, double view );

	bool carrying_changes ( const lathe::input& given );

}