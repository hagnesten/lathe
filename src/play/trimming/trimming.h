#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "play/drawing/drawing.h"
#include "world/world/world.h"

#define TRIMMING_DEEPEST 16
#define TRIMMING_GRAIN_SOLID 128

namespace play {

	struct trimmed_shapes {

		stock::list < stock::vector2 > corners;
		stock::list < int32_t > counts;

	};

	struct trimmed_memory {

		world::entity stencil;
		bool known = false;
		bool drawn = false;
		trimmed_shapes region;

	};

	bool trimming_apart ( const stock::vector2* a, int32_t a_count, const stock::vector2* b, int32_t b_count );

	void trimming_picture ( const code::module_picture& picture, float left, float top, float right, float bottom, stock::list < float >& points, stock::list < int32_t >& counts );

	void trimming_grains ( const code::module_picture& picture, stock::list < float >& points, stock::list < int32_t >& counts );

	void trimming_push ( trimmed_shapes& into, const stock::list < stock::vector2 >& shape );

	void trimming_half ( const stock::list < stock::vector2 >& shape, stock::vector2 a, stock::vector2 b, bool inside, stock::list < stock::vector2 >& out );

	void trimming_shape ( const stock::list < stock::vector2 >& shape, const stock::vector2* by, int32_t count, trimmed_shapes* inside, trimmed_shapes* outside );

	void trimming_run ( const trimmed_shapes& from, const trimmed_shapes& by, bool outside, trimmed_shapes& out );

	bool trimming_drawn ( const world::world& in, world::entity stencil, const drawing_frame& frame, trimmed_shapes& out );

	bool trimming_region ( const world::world& in, world::entity stencil, const drawing_frame& frame, int32_t depth, trimmed_shapes& out );

	bool trimming_holds ( const trimmed_shapes& shapes, stock::vector2 point );

	bool trimming_shows ( const world::world& in, world::entity one, const drawing_frame& frame, stock::vector2 point );

	void trimming_casters ( const world::world& in, world::entity one, const drawing_frame& frame, int32_t first_point, int32_t first_count, trimmed_memory& memory, stock::list < float >& points, stock::list < int32_t >& counts );

}