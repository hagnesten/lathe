#pragma once

#include "stock/essentials/integers/integers.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define VIEWER_SQUARE 16.0f
#define VIEWER_ZOOM 1.25f
#define VIEWER_SAMPLE 320.0f
#define VIEWER_SIZES 8
#define VIEWER_MARK 40.0f
#define VIEWER_SCROLL 48.0f
#define VIEWER_TRACK 4.0f
#define VIEWER_KNOB 10.0f
#define VIEWER_TIME 104.0f
#define VIEWER_GAP 8.0f
#define VIEWER_LINE 2.0f
#define VIEWER_REACH 6.0f

namespace workshop {

	struct viewer_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float zoom = 1.0f;

	};

	void views_viewer ( shell& made );

	void views_viewer_bar ( shell& made );

	void views_viewer_compare ( shell& made );

	void views_viewer_names ( shell& made );

	bool views_viewer_compared ( const looking_sheet& sheet );

	void views_viewer_rooms ( const looking_sheet& sheet, const float* room, float* first, float* second );

	viewer_box views_viewer_box ( const looking_sheet& sheet, float x, float y, float width, float height );

	viewer_box views_viewer_box_beside ( const looking_sheet& sheet, const float* room );

	void views_viewer_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_viewer_squares ( const shell& made, graphics::canvas& paint, const viewer_box& box, const float* room );

	bool views_viewer_measured ( graphics::canvas& paint, const stock::text& path, int32_t& width, int32_t& height, stock::text& problem );

	void views_viewer_shown ( const shell& made, graphics::canvas& paint, const viewer_box& box, const float* room, const stock::text& name );

	void views_viewer_roll ( shell& made, graphics::canvas& paint );

	bool views_viewer_rolled ( const shell& made, const char* name );

	void views_viewer_transport ( shell& made );

	void views_viewer_transport_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_viewer_letters ( shell& made, graphics::canvas& paint, const float* room );

	void views_viewer_pointer ( shell& made, const float* room );

}