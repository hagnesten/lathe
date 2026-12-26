#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/machines/machines.h"
#include "play/characters/characters.h"
#include "workshop/shell/shell.h"

#define MACHINE_BOX_WIDTH 150.0f
#define MACHINE_BOX_HEIGHT 40.0f
#define MACHINE_MARGIN 24.0f
#define MACHINE_GAP 48.0f
#define MACHINE_SIDE 240.0f
#define MACHINE_SIDE_LEAST 196.0f
#define MACHINE_SIDE_SHARE 0.4f
#define MACHINE_NAME_SHARE 0.35f
#define MACHINE_HINT_ROOM 900.0f
#define MACHINE_HEAD 9.0f
#define MACHINE_PICK 6.0f
#define MACHINE_TWIN 5.0f
#define MACHINE_SNAP 10.0f
#define MACHINE_DRAG_START 4.0f
#define MACHINE_MARK 3.0f
#define MACHINE_STATE_REMOVE 1000
#define MACHINE_TRANSITION_REMOVE 1001
#define MACHINE_HELD 2000

namespace workshop {

	enum class machine_page : uint8_t {

		STATES,
		SPREAD,
		GESTURES,
		POSES

	};

	struct machine_canvas {

		const char* key = nullptr;
		gui::viewport_draw draw = nullptr;

	};

	void views_machine ( shell& made );

	machine_page views_machine_page ( const shell& made, const animation::machine* shown );

	machine_canvas views_machine_canvas ( machine_page page );

	void views_machine_top ( shell& made, const animation::machine* shown, machine_page page, stock::text& wanted );

	void views_machine_beside ( shell& made, const animation::machine& shown, machine_page page, float width, stock::text& wanted );

	void views_machine_pointer ( shell& made, machine_page page, const gui::node& room );

	void views_machine_parameters ( shell& made, const animation::machine& shown, float width, stock::text& wanted );

	void views_machine_follow ( shell& made );

	const animation::machine* views_machine_load ( const shell& made );

	const stock::text& views_machine_lender ( const shell& made, const animation::machine& shown );

	bool views_machine_typed ( shell& made, const char* key, const char* shown, bool held, int32_t index, stock::text& typed );

	void views_machine_swaps ( shell& made, const animation::machine& shown, float width, stock::text& wanted );

	stock::text views_machine_clip ( const animation::machine& shown, int32_t layer );

	stock::text views_machine_target ( const shell& made, const animation::machine& shown );

	stock::text views_machine_state_line ( const shell& made, const animation::machine& shown, const char* action, const stock::text& state );

	uint64_t views_machine_character ( const shell& made );

	bool views_machine_live ( const shell& made, const animation::machine& shown, play::character_work& out );

	void views_machine_bar ( shell& made, const animation::machine* shown, stock::text& wanted );

	void views_machine_side ( shell& made, const animation::machine& shown, float width, stock::text& wanted );

	void views_machine_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_machine_box ( const shell& made, const animation::machine_layer& layer, int32_t state, float x, float y, float& left, float& top );

	bool views_machine_ends ( const shell& made, const animation::machine_layer& layer, const animation::machine_transition& one, float x, float y, float* out );

	int32_t views_machine_state_at ( const shell& made, const animation::machine_layer& layer, float x, float y, float px, float py );

	int32_t views_machine_transition_at ( const shell& made, const animation::machine_layer& layer, float x, float y, float px, float py );

	void views_machine_arrow ( graphics::canvas& paint, const float* ends, float width, const float* color );

	void views_machine_input ( shell& made, float x, float y, float width, float height );

	template < typename finder > stock::text views_machine_free_name ( const char* stem, int32_t number, const finder& taken ) {

		stock::text name = stock::writer ( ).add ( stem ).number ( number ).take ( );

		while ( taken ( name.get ( ) ) )
			name = stock::writer ( ).add ( stem ).number ( ++number ).take ( );

		return name;

	}

}