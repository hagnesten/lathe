#pragma once

#include "base/types/types.h"
#include "base/atomic/atomic.h"

#define ADDRESS_WAIT_FOREVER -1

namespace host {

	bool address_wait ( const base::atomic < uint32_t >& word, uint32_t expected, int64_t nanoseconds = ADDRESS_WAIT_FOREVER );

	void address_wake_one ( const base::atomic < uint32_t >& word );

	void address_wake_all ( const base::atomic < uint32_t >& word );

}