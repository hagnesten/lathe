#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "world/world/world.h"
#include "workshop/handling/handling.h"
#include "workshop/grips/grips.h"
#include "workshop/shell/shell.h"

#define GRIPS_SIDE 11.0f
#define GRIPS_PICK 9.0f
#define GRIPS_RADIUS 3.0f
#define GRIPS_DRAG_START 3.0f
#define GRIPS_FLAT 1.0e-4f
#define GRIPS_FACING 0.05f

namespace workshop {

	const animation::shelf_wiring* views_grips_rig ( const shell& made, const world::world& in, world::entity& one );

	bool views_grips_center ( const world::world& in, world::entity one, const animation::shelf_wiring& rig, int32_t grip, double* out );

	int32_t views_grips_at ( const shell& made, const world::world& in, const handle_view& view, float px, float py );

	bool views_grips_point ( const handle_view& view, const stock::quaternion& turn, const animation::wiring_grip& held, const double* center, float px, float py, double* out );

	bool views_grips_move ( shell& made, const world::world& in, const handle_view& view, bool over );

	void views_grips_steer ( shell& made, const world::world& in, const handle_view& view );

	void views_grips_draw ( const shell& made, const world::world& in, const handle_view& view, graphics::canvas& paint );

	void views_grips_side ( shell& made, const animation::wiring& shown, stock::text& wanted );

	void views_grips_picked ( shell& made, const animation::wiring& shown, stock::text& wanted );

}