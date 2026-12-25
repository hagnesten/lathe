#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define MATERIAL_VIEW_NAME 112.0f
#define MATERIAL_VIEW_PREVIEW 240.0f
#define MATERIAL_VIEW_PREVIEW_LEAST 160.0f
#define MATERIAL_VIEW_SHAPES 4
#define MATERIAL_VIEW_GROUPS 17
#define MATERIAL_VIEW_FIELDS 6
#define MATERIAL_VIEW_HEADER 28.0f
#define MATERIAL_VIEW_STEP 0.01
#define MATERIAL_VIEW_TURN 0.01f
#define MATERIAL_VIEW_LOOP 3600000
#define MATERIAL_VIEW_KNOB_MOST 1000000.0f

namespace workshop {

	struct material_group {

		const char* title = nullptr;
		const char* fields [ MATERIAL_VIEW_FIELDS ] = { };
		int32_t count = 0;

	};

	extern const material_group material_groups [ MATERIAL_VIEW_GROUPS ];

	void views_material ( shell& made );

	void views_material_blanks ( shell& made, stock::text& wanted );

	void views_material_missing ( shell& made, stock::text& wanted );

	void views_material_bar ( shell& made );

	void views_material_shapes ( shell& made, stock::text& wanted );

	void views_material_group ( shell& made, const material_group& group, stock::text& wanted );

	void views_material_from ( shell& made, stock::text& wanted );

	void views_material_row ( shell& made, int32_t field, stock::text& wanted );

	void views_material_numbers ( shell& made, int32_t field, stock::text& wanted );

	void views_material_value ( shell& made, const stock::text& line, const stock::text& part, float* values, int32_t count, bool color, float least, float most, stock::text& wanted );

	stock::text views_material_numbered ( const shell& made, const stock::text& line, const stock::text& part, const float* values, int32_t count );

	void views_material_link ( shell& made, const stock::text& part );

	void views_material_shared ( shell& made, const stock::text& line, const stock::text& part, const float* values, int32_t count, stock::text& wanted );

	void views_material_color ( shell& made, const stock::text& line, const stock::text& part, float* values, int32_t count, stock::text& wanted );

	void views_material_picture ( shell& made, const stock::text& line, const stock::text& shown, const char* browse, stock::text& wanted );

	void views_material_code ( shell& made, stock::text& wanted );

	void views_material_knob ( shell& made, const graphics::paint_knob& knob, stock::text& wanted );

	void views_material_knob_picture ( shell& made, const graphics::paint_picture& picture, stock::text& wanted );

	stock::text views_material_knob_line ( const shell& made, const stock::text& name );

	void views_material_title ( shell& made, const char* title );

	void views_material_choice ( shell& made, int32_t field, stock::text& wanted );

	void views_material_named ( shell& made, const char* key, const char* words, const char* tip, gui::tone ink );

	void views_material_undo ( shell& made, bool shown, const char* action, const stock::text& line, stock::text& wanted );

	bool views_material_tool ( shell& made, const char* words, const char* action, gui::glyph shape );

	bool views_material_browse ( shell& made, const char* field );

	stock::text views_material_line ( const shell& made, const char* action, int32_t field );

	stock::text views_material_free ( const shell& made );

	stock::text views_material_free_at ( const shell& made, const stock::text& stem );

	void views_material_drag ( shell& made, const gui::node& box );

	void views_material_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

}