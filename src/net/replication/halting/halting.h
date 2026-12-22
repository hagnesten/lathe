#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "sdk/lathe/lathe.h"

#define HALTING_KEPT 64
#define HALTING_SPEED 2
#define HALTING_PAUSED 4
#define HALTING_HALT 8

namespace net {

	struct halt {

		int64_t from = 0;
		int64_t to = 0;
		int64_t before = 0;

	};

	struct halting {

		stock::list < halt > kept;

	};

	void halting_note ( halting& of, int64_t tick, bool still );

	void halting_take ( halting& of, const halt& told );

	double halting_ran ( const halting& of, double tick );

	uint32_t halting_write ( const halting& of, const lathe::flow& now, int64_t tick, stock::pack_writer& out );

	bool halting_read ( stock::pack_reader& in, uint32_t facts, int64_t tick, lathe::flow& now, halt& last );

}