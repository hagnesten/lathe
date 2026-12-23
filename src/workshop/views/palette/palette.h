#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "play/tiling/tiling.h"
#include "workshop/shell/shell.h"

#define PALETTE_SWATCH 32.0f
#define PALETTE_GAP 2.0f
#define PALETTE_PADDING 6.0f
#define PALETTE_ACROSS_MOST 8
#define PALETTE_SHOWN_MOST 128
#define PALETTE_WARN_WIDTH 420.0f

namespace workshop {

	struct palette_layout {

		bool shown = false;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		int32_t across = 0;
		int32_t count = 0;

	};

	world::entity views_palette_map ( const shell& made, const world::world& in );

	palette_layout views_palette_layout ( const shell& made, const play::tiling_map& map, float x, float y, float width, float height );

	void views_palette_swatch ( const palette_layout& layout, int32_t index, float& sx, float& sy );

	int32_t views_palette_hit ( const palette_layout& layout, float px, float py );

	bool views_palette_inside ( const palette_layout& layout, float px, float py );

	bool views_palette_cell ( const shell& made, const world::world& in, world::entity one, float x, float y, float width, float height, float px, float py, int32_t& cx, int32_t& cy );

	void views_palette_draw ( shell& made, const world::world& in, graphics::canvas& paint, float x, float y, float width, float height );

	stock::text views_palette_problem ( const play::tiling_map& map );

	void views_palette_warn ( const shell& made, const play::tiling_map& map, const palette_layout& layout, graphics::canvas& paint, float x, float y, float width, float height );

	void views_palette_outline ( const shell& made, const play::tiling_map& map, const world::placed_transform& placed, int32_t cx, int32_t cy, graphics::canvas& paint, float x, float y, float width, float height, const float* color );

	bool views_palette_input ( shell& made, float x, float y, float width, float height );

	void views_palette_finish ( shell& made, world::world& in );

	void views_palette_tools ( shell& made );

}