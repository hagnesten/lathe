#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"
#include "workshop/views/motion/motion.h"

#define CUES_EVENTS 0
#define CUES_MARKS 1
#define CUES_ROWS 2
#define CUES_FIELD 132.0f
#define CUES_TIME_FIELD 56.0f
#define CUES_GRID 0.01f
#define CUES_REACH 6.0f

namespace workshop {

	struct cue_sheet {

		const animation::machine* made = nullptr;
		const char* path = "";
		stock::text clip;
		float length = 0.0f;

	};

	cue_sheet views_cues_sheet ( const shell& made, world::entity one, const animation::shelf_model& model );

	int32_t views_cues_rows ( const cue_sheet& sheet );

	const stock::list < animation::machine_event >& views_cues_list ( const cue_sheet& sheet, int32_t row );

	const animation::machine_event* views_cues_picked ( const shell& made, const cue_sheet& sheet );

	const char* views_cues_kind ( int32_t row );

	const char* views_cues_name ( const cue_sheet& sheet, int32_t row );

	float views_cues_snap ( const cue_sheet& sheet, float time );

	stock::text views_cues_line ( const cue_sheet& sheet, const char* action, int32_t row );

	void views_cues_draw ( const shell& made, const cue_sheet& sheet, const motion_box& box, graphics::canvas& paint );

	bool views_cues_input ( shell& made, const cue_sheet& sheet, const motion_box& box, bool over );

	void views_cues_bar ( shell& made, const cue_sheet& sheet, stock::text& wanted );

	void views_cues_field ( shell& made, const cue_sheet& sheet, const char* argument, const stock::text& shown, float width, stock::text& wanted );

}