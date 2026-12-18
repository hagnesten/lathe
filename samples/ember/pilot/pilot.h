#pragma once

#include "stock/essentials/integers/integers.h"
#include "samples/ember/arena/arena.h"

#define PILOT_LOOK_AHEAD 10.0f
#define PILOT_DANGER 130.0f

namespace ember {

	arena_input pilot_choose ( const arena& state );

	int8_t pilot_axis ( float value );

}