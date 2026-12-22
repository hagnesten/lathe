#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/machines/machines.h"
#include "workshop/shell/shell.h"

#define SPREAD_LEFT 52.0f
#define SPREAD_RIGHT 24.0f
#define SPREAD_TOP 32.0f
#define SPREAD_BOTTOM 40.0f
#define SPREAD_LEAST 8.0f
#define SPREAD_ROOM 0.15f
#define SPREAD_LABEL_GAP 56.0f
#define SPREAD_LABEL_WIDTH 80.0f
#define SPREAD_SNAP 0.1f
#define SPREAD_FINE 10000.0
#define SPREAD_DOT 5.0f
#define SPREAD_DOT_GROW 5.0f
#define SPREAD_PICK 10.0f
#define SPREAD_DRAG_START 3.0f
#define SPREAD_FIELD_X 1
#define SPREAD_FIELD_Y 2
#define SPREAD_FIELD_SPEED 3
#define SPREAD_LABELS 100
#define SPREAD_SIDES 6

namespace workshop {

	struct spread_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 1.0f;
		float height = 1.0f;
		float low [ 2 ] = { 0.0f, 0.0f };
		float high [ 2 ] = { 1.0f, 1.0f };
		bool flat = true;

	};

	struct spread_label {

		stock::text words;
		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	const animation::machine_state* views_spread_state ( const shell& made, const animation::machine& shown );

	void views_spread_range ( const animation::machine_state& state, float* out );

	spread_box views_spread_box ( const shell& made, const animation::machine_state& state, float x, float y, float width, float height );

	void views_spread_place ( const spread_box& box, float across, float up, float& x, float& y );

	void views_spread_dot ( const spread_box& box, const animation::machine_point& point, float& x, float& y );

	void views_spread_value ( const spread_box& box, float x, float y, float& across, float& up );

	stock::text views_spread_words ( const animation::machine_point& point, float weight );

	stock::text views_spread_preview ( const shell& made, const animation::machine& shown, const animation::machine_state& state, uint64_t character, bool playing );

	float views_spread_step ( float span, float pixels );

	float views_spread_round ( float value );

	void views_spread_probe ( const shell& made, const animation::machine& shown, const animation::machine_state& state, float* out );

	int32_t views_spread_moved ( const shell& made, const spread_box& box, animation::machine_state& state );

	int32_t views_spread_point_at ( const spread_box& box, const animation::machine_state& state, float x, float y );

	void views_spread_clips ( const shell& made, const animation::machine& shown, stock::list < stock::text >& out );

	void views_spread_bar ( shell& made, const animation::machine& shown, const animation::machine_state& state, stock::text& wanted );

	void views_spread_side ( shell& made, const animation::machine& shown, const animation::machine_state& state, float width, stock::text& wanted );

	void views_spread_axis ( shell& made, const animation::machine& shown, const animation::machine_state& state, bool down, stock::text& wanted );

	void views_spread_field ( shell& made, const char* title, const char* argument, float value, int32_t index, const stock::text& target, stock::text& wanted );

	void views_spread_grid ( const shell& made, graphics::canvas& paint, const spread_box& box );

	void views_spread_shares ( const shell& made, graphics::canvas& paint, const spread_box& box, const animation::machine_state& state );

	float views_spread_width ( const shell& made, const char* words );

	bool views_spread_free ( const stock::list < spread_label >& taken, const spread_label& one );

	bool views_spread_alone ( const spread_box& box, const animation::machine_state& state, const spread_label& one, int32_t point );

	void views_spread_labels ( const shell& made, const spread_box& box, const animation::machine_state& state, const float* weights, int32_t picked, const spread_label& view, stock::list < spread_label >& out );

	void views_spread_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_spread_pose ( shell& made, const animation::machine_state& state );

	void views_spread_input ( shell& made, float x, float y, float width, float height );

}