#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define GAME_ASPECT ( 16.0f / 9.0f )
#define GAME_FACE 3u
#define GAME_BAR 30.0f
#define GAME_NARROW 560.0f
#define GAME_ROOMY 860.0f

namespace workshop {

	void views_game ( shell& made );

	void views_game_tile ( shell& made, int32_t player );

	void views_game_bar ( shell& made );

	void views_game_device ( shell& made );

	void views_game_shape ( shell& made );

	void views_game_vision ( shell& made );

	int32_t views_game_size ( shell& made, int32_t width, int32_t height );

	void views_game_handling ( shell& made );

	void views_game_still ( shell& made );

	void views_game_still_bars ( shell& made );

	void views_game_gathered ( shell& made );

	void views_game_watch ( shell& made );

	void views_game_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_game_show ( const game_tile& tile, gui::stage& stage, code::live_screen& screen, graphics::canvas& paint, const float* fit, float width, float height, bool reached, bool steered );

	void views_game_fit ( const shell& made, float x, float y, float width, float height, float* out );

}