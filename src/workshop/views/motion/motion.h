#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"

#define MOTION_NAMES 188.0f
#define MOTION_RULER 24.0f
#define MOTION_ROW 20.0f
#define MOTION_KEY 7.0f
#define MOTION_LABEL_GAP 56.0f
#define MOTION_STEP_MOST 0.1
#define MOTION_END_ROOM 40.0f
#define MOTION_MAIN 2.0f

namespace workshop {

	struct motion_row {

		int32_t joint = -1;
		int32_t channel = -1;
		stock::text label;
		stock::list < float > times;

	};

	struct motion_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float time_left = 0.0f;
		float time_right = 0.0f;
		float cues_top = 0.0f;
		float rows_top = 0.0f;
		float rows_bottom = 0.0f;
		float curve_top = 0.0f;
		float curve_bottom = 0.0f;
		float scale = 1.0f;
		float offset = 0.0f;

	};

	world::entity views_motion_figure ( const shell& made );

	bool views_motion_wanted ( const shell& made );

	int32_t views_motion_clip ( const shell& made, world::entity one, const animation::shelf_model& model );

	float views_motion_length ( const shell& made, world::entity one, const animation::shelf_model& model );

	void views_motion_rows ( shell& made, world::entity one, const animation::shelf_model& model, stock::list < motion_row >& out );

	motion_box views_motion_box ( const shell& made, float x, float y, float width, float height, float length, int32_t cues );

	float views_motion_x ( const motion_box& box, float time );

	float views_motion_time ( const motion_box& box, float x );

	bool views_motion_inside ( const motion_box& box, float x );

	stock::text views_motion_fresh ( const animation::shelf_model& model );

	void views_motion_words ( const shell& made, graphics::canvas& paint, const char* words, float x, float middle, const float* color );

	void views_motion ( shell& made );

	void views_motion_bar ( shell& made, world::entity one, const animation::shelf_model& model, stock::text& wanted );

	void views_motion_play ( shell& made );

	void views_motion_pose ( shell& made, world::entity one, const animation::shelf_model& model );

	void views_motion_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_motion_input ( shell& made, float x, float y, float width, float height );

}