#pragma once

#include "base/types/types.h"

namespace host {

	void* machine_lock ( const char* name, int64_t wait_nanoseconds );

	void machine_unlock ( void* lock );

}