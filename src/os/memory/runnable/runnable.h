#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	void* runnable_take ( int64_t size );

	bool runnable_seal ( void* at, int64_t size );

	void runnable_give ( void* at, int64_t size );

}