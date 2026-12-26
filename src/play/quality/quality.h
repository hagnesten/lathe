#pragma once

#include "stock/essentials/integers/integers.h"
#include "play/computers/computers.h"
#include "play/drawing/drawing.h"

#define QUALITY_RING_LEAST 256
#define QUALITY_FEWER_MOST 4

namespace play {

	lathe::quality_3d quality_of ( const lathe::quality_3d& from );

	lathe::quality_3d quality_find ( world::world& in );

	lathe::quality_3d quality_find ( world::world& in, const computer& at );

	int32_t quality_samples ( const lathe::quality_3d& limits, int32_t anti_aliasing );

	void quality_eye ( const lathe::quality_3d& limits, drawing_eye& eye );

	void quality_light ( const lathe::quality_3d& limits, graphics::mesh_light& light );

}