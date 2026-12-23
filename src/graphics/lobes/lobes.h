#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LOBES_ROWS 33
#define LOBES_SAMPLES 512
#define LOBES_LEAST_FUZZ 0.005f

namespace graphics {

	extern const char* const lobes_plain_source;

	extern const char* const lobes_shared_source;

	extern const char* const lobes_full_source;

	extern const char* const lobes_own_source;

	float lobes_cloth_strength ( float facing, float rough );

	void lobes_table ( stock::list < uint16_t >& out );

}