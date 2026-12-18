#pragma once

#include "stock/essentials/integers/integers.h"

namespace os {

	void* machine_lock ( const char* name, int64_t wait_nanoseconds );

	void machine_unlock ( void* lock );

}