#pragma once

#include "graphics/hazes/hazes.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"

namespace play {

	void hazing_gather ( world::world& in, const drawing_eye& eye, double seconds, graphics::haze_scene& out );

	void hazing_mists ( world::world& in, const drawing_eye& eye, double seconds, graphics::haze_scene& out );

}