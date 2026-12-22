#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/motions/motions.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"
#include "workshop/views/motion/motion.h"

#define CURVING_PARTS 3
#define CURVING_REACH 7.0f
#define CURVING_APART 10.0f
#define CURVING_COARSE 128.0f
#define CURVING_FINE 2.0f
#define CURVING_PAD 0.15f
#define CURVING_PAD_TURN 5.0f
#define CURVING_PAD_PLACE 0.05f
#define CURVING_LETTER 24.0f

namespace workshop {

	struct curving_point {

		int32_t key = -1;
		float time = 0.0f;
		float value [ CURVING_PARTS ] = { };

	};

	struct curving_sheet {

		animation::motion_track track;
		stock::list < curving_point > points;
		float length = 0.0f;
		float low = 0.0f;
		float high = 1.0f;

	};

	struct curving_hit {

		int32_t point = -1;
		int32_t part = 0;
		int32_t handle = -1;

	};

	struct curving_place {

		float x = 0.0f;
		float middle = 0.0f;
		float width = 0.0f;
		bool valued = false;

	};

	bool views_curving_shown ( const shell& made );

	void views_curving_near ( const float* before, float* value );

	void views_curving_push ( const animation::motion_track& track, float time, int32_t key, stock::list < curving_point >& out );

	void views_curving_points ( const animation::motion_track& track, const motion_box& box, float length, stock::list < curving_point >& out );

	void views_curving_range ( const shell& made, curving_sheet& sheet );

	bool views_curving_sheet ( const shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, curving_sheet& out );

	float views_curving_y ( const curving_sheet& sheet, const motion_box& box, float value );

	int32_t views_curving_next ( const curving_sheet& sheet, int32_t point );

	void views_curving_handle ( const curving_sheet& sheet, const motion_box& box, int32_t point, int32_t part, int32_t handle, float& x, float& y );

	void views_curving_marks ( const curving_sheet& sheet, const motion_box& box, stock::list < int32_t >& out );

	curving_place views_curving_legend ( const shell& made, const motion_box& box, int32_t part );

	bool views_curving_find ( const shell& made, const curving_sheet& sheet, const motion_box& box, float x, float y, curving_hit& out );

	void views_curving_drag ( shell& made, const curving_sheet& sheet, const motion_box& box );

	void views_curving_bend ( const joint_sheet& dragged, animation::motion_track& track );

	void views_curving_dropped ( shell& made, const animation::shelf_model& model, int32_t channel );

	bool views_curving_input ( shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, bool over );

	void views_curving_draw ( const shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, graphics::canvas& paint );

	void views_curving_draw_part ( const shell& made, const curving_sheet& sheet, const motion_box& box, int32_t part, graphics::canvas& paint );

	void views_curving_draw_legend ( const shell& made, const animation::shelf_model& model, const curving_sheet& sheet, const motion_box& box, graphics::canvas& paint );

}