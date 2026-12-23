#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "graphics/meshes/meshes.h"
#include "models/trees/recipes/recipes.h"
#include "workshop/actions/actions.h"
#include "workshop/project/project.h"

#define PLANTING_MOST 200
#define PLANTING_APART 0.85f
#define PLANTING_GROWS 6.0f
#define PLANTING_STAGES 60

namespace workshop {

	struct planting_edit {

		stock::text path;
		stock::text file;
		stock::text before;
		models::tree_recipe made;

	};

	struct planting_sheet {

		stock::text path;
		stock::text shown;
		int64_t stamp = 0;
		stock::text problem;
		models::tree_recipe own;
		models::tree_recipe first;
		models::tree_recipe laid;
		models::tree_asked asked;
		bool row = false;
		int64_t growing = 0;
		int32_t dragged = -1;
		uint32_t folded = 0;
		stock::text browse;
		float yaw = 0.6f;
		float pitch = 0.12f;
		float away = 1.0f;
		float grip_x = 0.0f;
		float grip_y = 0.0f;
		bool turning = false;
		float reach = 0.0f;
		float top = 0.0f;
		graphics::scene_view view;

	};

	void planting_register ( action_registry& registry );

	bool planting_named ( const stock::text& path, stock::text& why );

	bool planting_open ( const action_context& at, const action_values& given, planting_edit& out, stock::text& why );

	bool planting_store ( action_context& at, const planting_edit& edit, action_result& out );

	bool planting_new ( action_context& at, const action_values& given, action_result& out );

	bool planting_set ( action_context& at, const action_values& given, action_result& out );

	bool planting_show ( action_context& at, const action_values& given, action_result& out );

	bool planting_place ( action_context& at, const action_values& given, action_result& out );

	bool planting_use ( action_context& at, const action_values& given, action_result& out );

	bool planting_variant ( const action_context& at, const action_values& given, planting_edit& edit, models::tree_asked& asked, models::tree_recipe& wanted, stock::text& why );

	double planting_number ( const action_values& given, const char* name, double usual );

	stock::text planting_free ( const project& game, const stock::text& stem );

	void planting_look ( planting_sheet& sheet, const project* game );

	void planting_measure ( planting_sheet& sheet );

	stock::text planting_path ( const planting_sheet& sheet, int32_t variant, float age );

}