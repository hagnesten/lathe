#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define GAME_ASPECT ( 16.0f / 9.0f )
#define GAME_FACE 3u
#define GAME_BAR 30.0f
#define GAME_STATS_MARGIN 8.0f
#define GAME_STATS_LINES 4

namespace workshop {

	void views_game ( shell& made );

	void views_game_bar ( shell& made );

	void views_game_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_game_stats ( const shell& made, const world::world& in, graphics::canvas& paint, float right, float y );

	void views_game_stats_lines ( const shell& made, int32_t entities, stock::list < stock::text >& out );

}