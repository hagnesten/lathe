#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define PINPOINTING_LEAST 0.0001f

namespace play {

	bool pinpointing_spot ( world::world& in, const lathe::ui_spot_ask& ask, lathe::ui_spot& out );

	bool pinpointing_flat ( world::world& in, world::entity camera, double x, double y, float width, float height, lathe::ui_spot& out );

	bool pinpointing_solid ( world::world& in, world::entity camera, const double* place, float width, float height, lathe::ui_spot& out );

}