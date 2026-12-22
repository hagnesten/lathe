#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/wiring/wiring.h"
#include "workshop/shell/shell.h"

#define RIG_BOX_WIDTH 160.0f
#define RIG_BOX_TITLE 24.0f
#define RIG_BOX_LINE 18.0f
#define RIG_BOX_END 6.0f
#define RIG_COLUMN 210.0f
#define RIG_CONTROL_STEP 36.0f
#define RIG_MARGIN 24.0f
#define RIG_PIN 4.0f
#define RIG_PIN_PICK 9.0f
#define RIG_BEND 60.0f
#define RIG_BEND_STEPS 16
#define RIG_SNAP 10.0f
#define RIG_DRAG_START 4.0f
#define RIG_LABEL_WIDTH 72.0f
#define RIG_HINT_ROOM 900.0f
#define RIG_NODE_REMOVE 1000
#define RIG_SOURCE_INDEX 100
#define RIG_GRIP_INDEX 200

namespace workshop {

	struct rig_spot {

		animation::wiring_from from = animation::wiring_from::FIXED;
		int32_t index = -1;
		int32_t slot = -1;
		bool output = false;

	};

	void views_wiring ( shell& made );

	void views_wiring_follow ( shell& made );

	const animation::wiring* views_wiring_load ( const shell& made );

	const animation::shelf_model* views_wiring_model ( const shell& made );

	stock::text views_wiring_line ( const shell& made, const char* action );

	stock::text views_wiring_node_line ( const shell& made, const animation::wiring_node& node );

	stock::text views_wiring_shown ( const animation::wiring& in, const animation::wiring_input& input );

	stock::text views_wiring_link ( const animation::wiring& in, const rig_spot& from, const animation::wiring_node& into, int32_t slot );

	void views_wiring_bar ( shell& made, const animation::wiring* shown, stock::text& wanted );

	void views_wiring_side ( shell& made, const animation::wiring& shown, float width, stock::text& wanted );

	void views_wiring_controls ( shell& made, const animation::wiring& shown, stock::text& wanted );

	void views_wiring_node ( shell& made, const animation::wiring& shown, stock::text& wanted );

	void views_wiring_joint ( shell& made, const char* label, const char* argument, const stock::text& now, const stock::text& line, int32_t index, stock::text& wanted );

	bool views_wiring_field ( shell& made, const char* label, const char* shown, int32_t index, stock::text& typed );

	float views_wiring_height ( const animation::wiring_node& node );

	void views_wiring_box ( const shell& made, const animation::wiring& shown, animation::wiring_from from, int32_t index, float x, float y, float* out );

	void views_wiring_pin ( const shell& made, const animation::wiring& shown, const rig_spot& at, float x, float y, float* out );

	void views_wiring_wire ( graphics::canvas& paint, const float* from, const float* to, float width, const float* color );

	void views_wiring_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_wiring_draw_node ( shell& made, graphics::canvas& paint, const animation::wiring& shown, int32_t index, float x, float y );

	rig_spot views_wiring_at ( const shell& made, const animation::wiring& shown, float x, float y, float px, float py );

	void views_wiring_input ( shell& made, float x, float y, float width, float height );

	void views_wiring_drop ( shell& made, const animation::wiring& shown, float x, float y );

}