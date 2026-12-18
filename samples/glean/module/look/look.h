#pragma once

#include "parts/parts.h"

namespace glean {

	[[lathe::system ( draw )]]
	void look_tally ( const tally& state, const lathe::view& seen, lathe::draw out );

	int32_t look_number ( char* into, int32_t at, int32_t value );

}