#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "models/trees/recipes/recipes.h"
#include "workshop/shell/shell.h"

#define TREE_VIEW_NAME 104.0f
#define TREE_VIEW_BESIDE 760.0f
#define TREE_VIEW_RECIPE 372.0f
#define TREE_VIEW_LABELS 440.0f
#define TREE_VIEW_ONE_ROW 640.0f
#define TREE_VIEW_NUMBER 68.0f
#define TREE_VIEW_PREVIEW 260.0f
#define TREE_VIEW_PREVIEW_LEAST 160.0f
#define TREE_VIEW_HEADER 28.0f
#define TREE_VIEW_GROUPS 6
#define TREE_VIEW_ROW 5
#define TREE_VIEW_TURN 0.01f
#define TREE_VIEW_PITCH_MOST 1.3f
#define TREE_VIEW_ZOOM 1.15f
#define TREE_VIEW_NEAREST 0.15f
#define TREE_VIEW_FARTHEST 4.0f
#define TREE_VIEW_PERSON 1.8f
#define TREE_VIEW_FIELD 0.6f
#define TREE_VIEW_LOOP 3600000

namespace workshop {

	struct tree_group {

		const char* title = nullptr;
		int32_t first = 0;
		int32_t count = 0;
		int32_t limb = -1;

	};

	extern const tree_group tree_groups [ TREE_VIEW_GROUPS ];

	void views_tree ( shell& made );

	void views_tree_bar ( shell& made, stock::text& wanted );

	void views_tree_missing ( shell& made );

	void views_tree_kinds ( shell& made, stock::text& wanted );

	void views_tree_preview ( shell& made, float height, stock::text& wanted );

	void views_tree_tools ( shell& made, float width, stock::text& wanted );

	void views_tree_growth ( shell& made );

	void views_tree_places ( shell& made, stock::text& wanted );

	void views_tree_recipe ( shell& made, stock::text& wanted );

	void views_tree_header ( shell& made, int32_t group );

	void views_tree_row ( shell& made, int32_t at, stock::text& wanted );

	void views_tree_number ( shell& made, int32_t at, stock::text& wanted );

	void views_tree_color ( shell& made, int32_t at, stock::text& wanted );

	void views_tree_choice ( shell& made, int32_t at, stock::text& wanted );

	void views_tree_picture ( shell& made, int32_t at, stock::text& wanted );

	void views_tree_named ( shell& made, const char* key, const char* words, const char* tip );

	bool views_tree_browse ( shell& made, const char* field );

	stock::text views_tree_line ( const shell& made, int32_t at );

	stock::text views_tree_label ( int32_t at );

	bool views_tree_curved ( const models::tree_row& row );

	double views_tree_spot ( const models::tree_row& row, double value );

	double views_tree_value ( const models::tree_row& row, double spot );

	void views_tree_drag ( shell& made, const gui::node& box );

	void views_tree_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_tree_light ( const shell& made, graphics::scene_view& view, float reach );

	float views_tree_age ( const planting_sheet& sheet );

}