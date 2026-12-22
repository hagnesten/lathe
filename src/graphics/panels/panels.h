#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define PANELS_SIDE 17
#define PANELS_ROWS 33

namespace graphics {

	extern const char* const panels_shader_source;

	extern const float panels_lobes [ PANELS_SIDE * PANELS_SIDE ] [ 4 ];

	void panels_table ( stock::list < uint16_t >& out );

}