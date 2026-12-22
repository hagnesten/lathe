#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "animation/skeletal/shelf/shelf.h"
#include "workshop/faces/faces.h"
#include "workshop/shell/shell.h"

#define FACES_NAME_WIDTH 132.0f
#define FACES_RANGE_WIDTH 56.0f

namespace workshop {

	struct face_range {

		const char* title = "";
		const char* names [ 2 ] = { "", "" };
		float values [ 2 ] = { 0.0f, 0.0f };

	};

	void views_faces_row ( shell& made, const animation::face_map& map, const stock::text& control, bool joint, int32_t index );

	void views_faces_controls ( shell& made, const animation::shelf_model& model, const animation::shelf_face& face );

	void views_faces_range ( shell& made, const face_range& range, int32_t index, const stock::text& line, stock::text& wanted );

	void views_faces_source ( shell& made, const animation::face_source& one, const stock::text& target, int32_t index, stock::text& wanted );

	void views_faces_sources ( shell& made, uint64_t id, const animation::shelf_model& model, const animation::shelf_face& face, stock::text& wanted );

}