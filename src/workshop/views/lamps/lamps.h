#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/positions/positions.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define LAMPS_ROUND 128
#define LAMPS_CORNER 32
#define LAMPS_RAYS 3
#define LAMPS_RAY_GAP 0.5f
#define LAMPS_ARROW 0.2f

namespace workshop {

	bool views_lamps_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out );

	void views_lamps_line ( const world::placed_transform& placed, stock::vector2 from, stock::vector2 to, stock::list < stock::vector3d >& out );

	void views_lamps_arc ( const world::placed_transform& placed, stock::vector2 middle, float radius, float from, float to, int32_t parts, stock::list < stock::vector3d >& out );

	void views_lamps_spot ( const world::placed_transform& placed, float reach, float cone, float inner, stock::list < stock::vector3d >& out );

	void views_lamps_area ( const world::placed_transform& placed, float reach, stock::vector2 half, stock::list < stock::vector3d >& out );

	void views_lamps_sun ( const world::placed_transform& placed, float reach, stock::list < stock::vector3d >& out );

	bool views_lamps_own ( shell& made, const world::world& in, world::entity one, stock::text& pending );

	void views_lamps_draw ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height );

}