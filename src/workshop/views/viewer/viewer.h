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

	viewer_box views_viewer_box ( const looking_sheet& sheet, float x, float y, float width, float height );

	void views_viewer_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_viewer_squares ( const shell& made, graphics::canvas& paint, const viewer_box& box, const float* room );

	void views_viewer_picture ( shell& made, graphics::canvas& paint, const float* room );

	void views_viewer_film ( shell& made, graphics::canvas& paint, const float* room );

	void views_viewer_transport ( shell& made );

	void views_viewer_transport_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_viewer_letters ( shell& made, graphics::canvas& paint, const float* room );

	void views_viewer_pointer ( shell& made, const float* room );

}