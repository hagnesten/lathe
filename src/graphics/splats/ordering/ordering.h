#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define ORDERING_DIGITS 65536

namespace graphics {

	void ordering_far_first ( const float* places, int32_t count, const float* toward, uint32_t* out );

	bool ordering_toward ( const float* model, const float* view_projection, float* out );

	bool ordering_seen ( const float* model, const float* view_projection, const float* low, const float* high );

}