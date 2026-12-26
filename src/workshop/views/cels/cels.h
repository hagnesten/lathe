#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "play/cels/shelf/shelf.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

#define CELS_VIEW_STRIP 92.0f
#define CELS_VIEW_STEP 56.0f
#define CELS_VIEW_STEP_MOST 224.0f
#define CELS_VIEW_GAP 4.0f
#define CELS_VIEW_GRIP 8.0f
#define CELS_VIEW_MARK 5.0f
#define CELS_VIEW_NUMBER 72.0f
#define CELS_VIEW_NUMBER_NARROW 52.0f
#define CELS_VIEW_WAY_NARROW 88.0f
#define CELS_VIEW_NAME 128.0f
#define CELS_VIEW_LIST 168.0f
#define CELS_VIEW_LIST_NARROW 96.0f
#define CELS_VIEW_NARROW 640.0f
#define CELS_VIEW_LABEL 48.0f
#define CELS_VIEW_LEAST 160.0f
#define CELS_VIEW_PIVOT "pivot"
#define CELS_VIEW_PLAYS "Plays the clip"
#define CELS_VIEW_FOLLOWS "As its parent"

namespace workshop {

	struct cels_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;

	};

	struct cels_shown {

		world::entity one;
		lathe::sprite_2d sprite;
		stock::text path;
		stock::text picture;
		stock::text problem;
		const play::cel_sheet* sheet = nullptr;
		int32_t clip = -1;
		bool narrow = false;

	};

	void views_cels ( shell& made );

	bool views_cels_read ( const shell& made, cels_shown& out );

	void views_cels_start ( shell& made, const char* words, bool sprite );

	void views_cels_clips ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_cels_clip ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_cels_step ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_cels_points ( shell& made, const cels_shown& shown, stock::text& wanted );

	void views_cels_sheet_input ( shell& made, const cels_shown& shown, const cels_box& box, stock::text& wanted );

	void views_cels_strip_input ( shell& made, const cels_shown& shown, const cels_box& box );

	void views_cels_preview_input ( shell& made, const cels_shown& shown, const cels_box& box, stock::text& wanted );

	bool views_cels_frames ( const play::cel_clip& clip, int32_t at, int32_t frame, stock::text& out );

	action_line views_cels_line ( const shell& made, const char* action );

	bool views_cels_named ( shell& made, const char* key, const char* name, const char* value, float width, bool narrow, stock::text& typed );

	bool views_cels_number ( shell& made, const char* key, const char* name, double value, double step, bool narrow, double& typed );

	cels_box views_cels_place ( const shell& made, int32_t node );

	bool views_cels_window ( const cels_shown& shown, int32_t frame, float* window );

	cels_box views_cels_fit ( const cels_box& in, float wide, float high );

	bool views_cels_measure ( const cels_shown& shown, float& wide, float& high );

	cels_box views_cels_cell ( const cels_shown& shown, const cels_box& sheet, int32_t frame );

	cels_box views_cels_step_box ( const shell& made, const play::cel_clip& clip, const cels_box& strip, int32_t index );

	int32_t views_cels_frame ( const shell& made, const cels_shown& shown );

	void views_cels_sheet_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_cels_strip_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_cels_preview_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_cels_picture ( graphics::canvas& paint, const cels_shown& shown, int32_t frame, const cels_box& box );

	bool views_cels_key ( shell& made, const world::world& in, world::entity one, const world::field_record& field, stock::text& pending );

}