#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"

#define ADDRESS_WAIT_FOREVER -1

namespace os {

	bool address_wait ( const stock::atomic < uint32_t >& word, uint32_t expected, int64_t nanoseconds = ADDRESS_WAIT_FOREVER );

	void address_wake_one ( const stock::atomic < uint32_t >& word );

	void address_wake_all ( const stock::atomic < uint32_t >& word );

}