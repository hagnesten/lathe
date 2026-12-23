#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "sdk/lathe/lathe.h"
#include "code/loader/host/host.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"

#define RIBBONS_PIECES_MOST 8192
#define RIBBONS_CELLS_MOST 16384
#define RIBBONS_LEAST 0.01f
#define RIBBONS_MITER 2.0f
#define RIBBONS_CORNERS_MOST 64

namespace play {

	struct ribbon_corner {

		stock::vector2 at;
		stock::vector2 look;

	};

	struct ribbon_window {

		stock::vector2 low;
		stock::vector2 high;

	};

	struct ribbon_mesh {

		stock::list < float > points;
		stock::list < float > corners;
		code::module_mesh shown;

	};

	bool ribbons_meshes ( const world::world& in, const drawing_item& item, const drawing_frame& view, ribbon_mesh& fill, ribbon_mesh& edge );

	void ribbons_edge ( const stock::list < stock::vector2 >& line, bool closed, const lathe::ribbon_2d& look, stock::list < ribbon_corner >& out );

	stock::vector2 ribbons_side ( const stock::list < stock::vector2 >& line, bool closed, int32_t index );

	void ribbons_quad ( stock::vector2 from, stock::vector2 from_side, stock::vector2 to, stock::vector2 to_side, float start, float end, stock::list < ribbon_corner >& out );

	void ribbons_fill ( const stock::list < stock::vector2 >& line, float tile, const ribbon_window& seen, stock::list < ribbon_corner >& out );

	int32_t ribbons_clip ( const ribbon_corner* from, int32_t count, int32_t axis, float limit, bool above, ribbon_corner* out );

	void ribbons_screen ( const stock::list < ribbon_corner >& from, const world::placed_transform& placed, const drawing_frame& view, ribbon_mesh& out );

	ribbon_window ribbons_seen ( const world::placed_transform& placed, const drawing_frame& view );

}