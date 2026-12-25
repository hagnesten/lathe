#pragma once

#include "stock/strings/text/text.h"

#define ENGINE_FULL "full"

#ifdef LATHE_LIGHT
#define ENGINE_LIGHT true
#else
#define ENGINE_LIGHT false
#endif

namespace ship {

	struct engine_choice {

		stock::text program;
		stock::text lighter;

	};

	engine_choice engine_choose ( const stock::text& running, bool light );

	bool engine_outdated ( const stock::text& root, int64_t made, int64_t running );

}