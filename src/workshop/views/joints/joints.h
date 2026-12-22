#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"
#include "workshop/views/motion/motion.h"

#define JOINTS_GRID 0.01f
#define JOINTS_REACH 6.0f
#define JOINTS_BOX_LEAST 3.0f
#define JOINTS_ZOOM_STEP 1.25f
#define JOINTS_ZOOM_MOST 200.0f
#define JOINTS_FOLD 14.0f
#define JOINTS_FOLD_ICON 10.0f
#define JOINTS_NAME 112.0f
#define JOINTS_FIELD 52.0f
#define JOINTS_BOX_FILL 0.15f
#define JOINTS_NARROW 640.0f
#define JOINTS_KEYS 7100

namespace workshop {

	struct joint_group {

		int32_t channel = -1;
		float first = 0.0f;
		stock::text times;
		stock::text joints;

	};

	void views_joints_settle ( shell& made, world::entity one, const animation::shelf_model& model );

	bool views_joints_before ( const joint_pick& a, const joint_pick& b );

	int32_t views_joints_place ( const stock::list < joint_pick >& in, const joint_pick& pick );

	bool views_joints_has ( const stock::list < joint_pick >& in, int32_t joint, int32_t channel, float time );

	bool views_joints_picked ( const joint_sheet& sheet, const motion_row& row, float time );

	int32_t views_joints_track ( const animation::shelf_model& model, int32_t clip, int32_t joint, int32_t channel );

	void views_joints_times ( const animation::shelf_model& model, int32_t clip, const models::model_channel& channel, stock::list < float >& out );

	void views_joints_pick ( joint_sheet& sheet, const animation::shelf_model& model, int32_t clip, const motion_row& row, float time, bool on );

	void views_joints_rest ( const joint_sheet& sheet, const animation::shelf_model& model, stock::list < motion_row >& rows );

	void views_joints_open ( joint_sheet& sheet, const animation::shelf_model& model, int32_t clip, stock::list < motion_row >& rows );

	bool views_joints_keyed ( const animation::shelf_model& model, int32_t clip, int32_t joint, int32_t channel );

	uint32_t views_joints_curve ( const animation::shelf_model& model, int32_t clip, const motion_row& row, float time );

	void views_joints_groups ( const stock::list < joint_pick >& picks, const animation::shelf_model& model, stock::list < joint_group >& out );

	stock::text views_joints_line ( const shell& made, const char* action, const stock::text& clip );

	void views_joints_each ( shell& made, const animation::shelf_model& model, const char* action, const char* title, const char* rest );

	void views_joints_delete ( shell& made, const animation::shelf_model& model );

	void views_joints_paste ( shell& made, const animation::shelf_model& model );

	void views_joints_everything ( shell& made, const animation::shelf_model& model );

	bool views_joints_shortcut ( shell& made, const char* chord );

	void views_joints_reveal ( shell& made, const motion_box& box, const stock::list < motion_row >& rows );

	void views_joints_zoom ( shell& made, const motion_box& box, float length, bool over );

	bool views_joints_input ( shell& made, world::entity one, const animation::shelf_model& model, const motion_box& box, const stock::list < motion_row >& rows, float length, bool over );

	void views_joints_dropped ( shell& made, const animation::shelf_model& model, const motion_box& box, const stock::list < motion_row >& rows, float length );

	void views_joints_double ( shell& made, const animation::shelf_model& model, const motion_row& row, float time );

	void views_joints_draw ( const shell& made, const animation::shelf_model& model, const motion_box& box, const motion_row& row, float middle, graphics::canvas& paint );

	void views_joints_box ( const shell& made, const motion_box& box, graphics::canvas& paint );

	void views_joints_bar ( shell& made, world::entity one, const animation::shelf_model& model, stock::text& wanted );

	bool views_joints_bar_thin ( shell& made );

	void views_joints_bar_clip ( shell& made, const animation::shelf_model& model, int32_t clip, stock::text& wanted );

	void views_joints_bar_joint ( shell& made, world::entity one, const animation::shelf_model& model, int32_t clip, bool narrow, stock::text& wanted );

	void views_joints_bar_values ( shell& made, world::entity one, const animation::shelf_model& model, int32_t clip, stock::text& wanted );

	void views_joints_bar_picked ( shell& made, const animation::shelf_model& model, int32_t clip );

	void views_joints_asked ( shell& made );

	void views_joints_try ( shell& made, world::entity one, const animation::shelf_model& model, int32_t channel, const float* shown );

}