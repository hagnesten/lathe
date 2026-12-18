#pragma once

#include "stock/essentials/integers/integers.h"

#define ENTROPY_LINUX_CALL 318
#define ENTROPY_STEP_MOST 256

namespace os {

	bool entropy_fill ( void* into, int64_t size );

}