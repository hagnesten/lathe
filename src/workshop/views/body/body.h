#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/shell/shell.h"

#define BODY_PART_WIDTH 148.0f
#define BODY_NOTE_WIDTH 220.0f
#define BODY_NARROW 600.0f

namespace workshop {

	void views_body ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted );

	stock::text views_body_title ( const stock::text& part );

	const char* views_body_joint ( const animation::shelf_model& model, int32_t joint );

	void views_body_note ( shell& made, const stock::text& words, gui::tone tone );

	void views_body_parts ( shell& made, const animation::shelf_model& model );

	void views_body_joints ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted );

	void views_body_borrowed ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted );

	void views_body_flesh ( shell& made, uint64_t id, const animation::shelf_model& model, stock::text& wanted );

}