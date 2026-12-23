#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "animation/skins/skins.h"
#include "play/drawing/drawing.h"
#include "workshop/shell/shell.h"

#define BONES_VIEW_WIDTH_LEAST 4.0f
#define BONES_VIEW_WIDTH_MOST 14.0f
#define BONES_VIEW_JOINT 4.0f
#define BONES_VIEW_REACH 6.0f
#define BONES_VIEW_TURN_FROM 0.3f

namespace workshop {

	bool views_bones_art ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_bones_entity ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height, bool over );

	void views_bones_overlay ( const shell& made, const world::world& in, const stock::list < play::drawing_item >& items, graphics::canvas& paint, float x, float y, float width, float height );

	void views_bones_bone ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height, const float* color, float thickness );

	bool views_bones_skin ( const shell& made, const world::world& in, world::entity one, graphics::canvas& paint, float x, float y, float width, float height );

	void views_bones_outline ( const shell& made, const animation::skin_mesh& mesh, graphics::canvas& paint, float x, float y, float width, float height, const float* color, float thickness );

	int32_t views_bones_hit ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py );

	bool views_bones_inside ( const animation::skin_mesh& mesh, double wx, double wy );

	bool views_bones_turning ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py );

	void views_bones_screen ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float& ox, float& oy, float& tx, float& ty );

}