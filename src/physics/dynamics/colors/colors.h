#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define COLORS_MOST 64

namespace physics {

	struct coloring {

		stock::list < uint64_t > taken;
		stock::list < uint8_t > colors;
		stock::list < int32_t > starts;
		stock::list < int32_t > order;

	};

	void colors_start ( coloring& into, int32_t motions );

	void colors_add ( coloring& into, int32_t a, int32_t b );

	void colors_finish ( coloring& of );

	int32_t colors_count ( const coloring& of );

}