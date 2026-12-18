#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define PLAY_SHOT_TICKS 1500

namespace program {

	int32_t play_run ( const stock::list < stock::text >& arguments );

}