#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "graphics/lighting/lighting.h"
#include "code/loader/host/host.h"
#include "play/drawing/drawing.h"
#include "play/lineup/lineup.h"

#define GLOWING_PIXELS_MOST 16u

namespace play {

	bool glowing_flood ( world::world& in, const drawing_frame& frame, graphics::flat_flood& out );

	void glowing_gather ( world::world& in, const drawing_frame& frame, lineup_state& kept );

	void glowing_add ( const world::world& in, const drawing_item& item, const drawing_frame& frame, lineup_state& kept );

	graphics::flat_glow glowing_picture ( const code::module_picture& from );

}