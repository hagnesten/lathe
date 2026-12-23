#pragma once

#include "graphics/clouds/clouds.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"

namespace play {

	float clouding_place ( double at, double drifted, double size );

	void clouding_gather ( world::world& in, const drawing_eye& eye, double seconds, graphics::cloud_layer& out );

}