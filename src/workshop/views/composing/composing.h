#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/composing/composing.h"
#include "play/characters/characters.h"
#include "workshop/calling/calling.h"
#include "workshop/shell/shell.h"

#define POSES_REMOVE 1100
#define POSES_SHOW 1101
#define POSES_LABELS 300
#define POSES_SLOTS 320

namespace workshop {

	struct pose_spot {

		int32_t node = -1;
		int32_t slot = -1;
		bool output = false;

	};

	int32_t views_composing_picked ( const shell& made, const animation::machine& shown );

	bool views_composing_held ( const shell& made, const animation::machine& shown );

	action_line views_composing_line ( const shell& made, const char* action, const stock::text& pose );

	stock::text views_composing_kind ( const animation::machine& shown, const animation::pose_node& node );

	stock::text views_composing_amount ( const animation::machine& shown, const animation::pose_node& node, const play::character_work* running );

	bool views_composing_timed ( const animation::pose_node& node );

	int32_t views_composing_lines ( const animation::pose_node& node );

	void views_composing_box ( const shell& made, const animation::machine& shown, int32_t node, float x, float y, float* out );

	void views_composing_pin ( const shell& made, const animation::machine& shown, const pose_spot& at, float x, float y, float* out );

	pose_spot views_composing_at ( const shell& made, const animation::machine& shown, float x, float y, float px, float py );

	void views_composing_frame ( const shell& made, graphics::canvas& paint, const float* box, bool picked );

	void views_composing_dot ( graphics::canvas& paint, const float* pin, const float* color );

	void views_composing_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_composing_draw_wires ( shell& made, graphics::canvas& paint, const animation::machine& shown, const play::character_work* running, const uint8_t* needed, float x, float y );

	void views_composing_draw_node ( shell& made, graphics::canvas& paint, const animation::machine& shown, int32_t index, const play::character_work* running, bool used, float x, float y );

	void views_composing_draw_character ( shell& made, graphics::canvas& paint, const animation::machine& shown, float x, float y );

	void views_composing_bar ( shell& made, const animation::machine& shown, stock::text& wanted );

	void views_composing_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted );

	void views_composing_node ( shell& made, const animation::machine& shown, const animation::pose_node& node, stock::text& wanted );

	bool views_composing_field ( shell& made, const char* label, const char* value, bool held, int32_t index, stock::text& typed );

	bool views_composing_choice ( shell& made, const char* label, const char* now, const stock::list < stock::text >& options, bool held, int32_t index, stock::text& typed );

	void views_composing_input ( shell& made, float x, float y, float width, float height );

	void views_composing_drop ( shell& made, const animation::machine& shown, float x, float y );

}