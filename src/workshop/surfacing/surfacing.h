#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "graphics/paints/paints.h"
#include "models/materials/materials.h"
#include "workshop/actions/actions.h"
#include "workshop/compiling/compiling.h"
#include "workshop/project/project.h"

namespace workshop {

	struct surfacing_edit {

		stock::text path;
		stock::text file;
		stock::text before;
		models::material made;

	};

	struct surfacing_sheet {

		stock::text path;
		stock::text shown;
		stock::list < stock::text > files;
		int64_t stamp = 0;
		stock::text problem;
		models::material own;
		models::material laid;
		graphics::paint_program paint;
		compile_bench bench;
		stock::text linking;
		stock::text browse;
		graphics::solid shape = graphics::solid::SPHERE;
		float turn = 0.6f;
		float grip = 0.0f;
		bool turning = false;
		graphics::scene_view view;

	};

	void surfacing_register ( action_registry& registry );

	bool surfacing_named ( const stock::text& path, stock::text& why );

	bool surfacing_open ( const action_context& at, const action_values& given, surfacing_edit& out, stock::text& why );

	bool surfacing_store ( action_context& at, const surfacing_edit& edit, const char* title, action_result& out );

	bool surfacing_new ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_set ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_code ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_knob ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_clear ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_from ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_flat ( const world::world& in, world::entity one );

	bool surfacing_use ( action_context& at, const action_values& given, action_result& out );

	bool surfacing_show ( action_context& at, const action_values& given, action_result& out );

	int64_t surfacing_stamp ( const surfacing_sheet& sheet );

	void surfacing_look ( surfacing_sheet& sheet, const project* game );

	void surfacing_load ( surfacing_sheet& sheet, const project& game );

}