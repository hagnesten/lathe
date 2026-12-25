#pragma once

#include "stock/essentials/integers/integers.h"

#define COLLATING_SEVERAL 3005
#define COLLATING_JOINED 964
#define COLLATING_POOL 8451

namespace stock {

	extern const uint32_t collating_several [ COLLATING_SEVERAL * 2 ];

	extern const uint32_t collating_joined [ COLLATING_JOINED * 4 ];

	extern const uint32_t collating_pool [ COLLATING_POOL ];

}