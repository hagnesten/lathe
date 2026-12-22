#pragma once

#include "stock/essentials/integers/integers.h"

extern "C" {

	void start ( );

}

namespace program {

	int32_t begin ( bool& leaks );

	int32_t leave ( int32_t code );

}