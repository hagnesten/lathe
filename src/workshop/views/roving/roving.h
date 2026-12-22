#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/roving/roving.h"
#include "workshop/shell/shell.h"

#define ROVE_LABEL_WIDTH 80.0f
#define ROVE_ROOM 1.2f
#define ROVE_LEAST_REACH 0.5f
#define ROVE_PICKED 6.0f
#define ROVE_ASKED 2.0f
#define ROVE_NAMES_MOST 48
#define ROVE_DOT 6.0f
#define ROVE_DOT_PICK 7.0f
#define ROVE_DOTS_MOST 4096
#define ROVE_HANDLE 11.0f
#define ROVE_HANDLE_PICK 9.0f
#define ROVE_SNAP 0.1f
#define ROVE_RINGS 6
#define ROVE_HINT_ROOM 760.0f
#define ROVE_CLIP_INDEX 400
#define ROVE_SETTING_INDEX 420

namespace workshop {

	struct rove_plot {

		float middle [ 2 ] = { 0.0f, 0.0f };
		float scale = 1.0f;
		float reach = 1.0f;

	};

	struct rove_words {

		stock::list < stock::vector4 > taken;
		float from = 0.0f;
		float until = 0.0f;

	};

	struct rove_look {

		bool playing = false;
		animation::rove_ask ask;
		animation::rove_pick picked;

	};

	void views_roving ( shell& made );

	void views_roving_follow ( shell& made );

	stock::text views_roving_path ( const world::world& in, uint64_t id );

	const animation::shelf_roving* views_roving_kept ( const shell& made, stock::text& why );

	stock::text views_roving_line ( const shell& made, const char* action );

	rove_look views_roving_look ( const shell& made, const animation::shelf_roving& kept );

	void views_roving_bar ( shell& made, const animation::shelf_roving* kept, stock::text& wanted );

	void views_roving_side ( shell& made, const animation::shelf_roving& kept, float width, stock::text& wanted );

	void views_roving_search ( shell& made, const animation::shelf_roving& kept );

	bool views_roving_field ( shell& made, const char* label, const stock::text& shown, int32_t index, stock::text& typed );

	void views_roving_line_of ( shell& made, const char* label, const stock::text& value, int32_t index );

	void views_roving_clip ( shell& made, const animation::shelf_roving& kept, stock::text& wanted );

	void views_roving_settings ( shell& made, const animation::shelf_roving& kept, stock::text& wanted );

	rove_plot views_roving_plot ( const animation::shelf_roving& kept, float x, float y, float width, float height );

	void views_roving_spot ( const rove_plot& plot, float sideways, float forward, float* out );

	void views_roving_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_roving_draw_word ( const shell& made, graphics::canvas& paint, rove_words& words, const char* word, float left, float top, const float* color );

	void views_roving_draw_rings ( const shell& made, graphics::canvas& paint, const rove_plot& plot );

	void views_roving_draw_speeds ( const shell& made, graphics::canvas& paint, const rove_plot& plot, rove_words& words );

	float views_roving_step ( const rove_plot& plot );

	void views_roving_draw_dots ( const shell& made, graphics::canvas& paint, const animation::shelf_roving& kept, const rove_plot& plot );

	void views_roving_draw_names ( const shell& made, graphics::canvas& paint, const animation::shelf_roving& kept, const rove_plot& plot, rove_words& words );

	void views_roving_draw_path ( graphics::canvas& paint, const rove_plot& plot, const float* led, float wide, const float* color );

	int32_t views_roving_at ( const animation::shelf_roving& kept, const rove_plot& plot, float px, float py );

	void views_roving_input ( shell& made, const animation::shelf_roving& kept, float x, float y, float width, float height );

}