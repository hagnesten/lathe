#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LOOKUP_FIRST_SLOTS 64

namespace stock {

	struct lookup {

		list < uint64_t > keys;
		list < int32_t > values;
		int32_t used = 0;

	};

	uint64_t lookup_mix ( uint64_t key );

	int32_t lookup_find ( const lookup& table, uint64_t key );

	void lookup_grow ( lookup& table );

	void lookup_set ( lookup& table, uint64_t key, int32_t value );

	void lookup_clear ( lookup& table );

}