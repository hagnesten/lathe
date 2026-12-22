#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "graphics/canvas/canvas.h"
#include "workshop/cutting/cutting.h"
#include "workshop/shell/shell.h"

#define WAVE_RULER 22.0f
#define WAVE_LOOPS 20.0f
#define WAVE_GRIP 8.0f
#define WAVE_REACH 6.0f
#define WAVE_ZOOM 0.8
#define WAVE_LEAST_FRAMES 32
#define WAVE_TICK_GAP 56.0
#define WAVE_DRAG_START 3.0f

namespace workshop {

	struct wave_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float top = 0.0f;
		float bottom = 0.0f;
		double first = 0.0;
		double across = 1.0;

	};

	void views_wave ( shell& made );

	void views_wave_bar ( shell& made, stock::text& wanted );

	void views_wave_side ( shell& made, float width, stock::text& wanted );

	void views_wave_number ( shell& made, const char* words, const char* name, double& value, const char* none, stock::text& wanted );

	void views_wave_fact ( shell& made, const char* words, const stock::text& value, gui::tone tone = gui::tone::TEXT );

	stock::text views_wave_line ( const shell& made, const char* action );

	wave_box views_wave_box ( const shell& made, float x, float y, float width, float height );

	float views_wave_x ( const wave_box& box, double second );

	double views_wave_second ( const wave_box& box, float x );

	void views_wave_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_wave_draw_ruler ( shell& made, graphics::canvas& paint, const wave_box& box );

	void views_wave_draw_lane ( shell& made, graphics::canvas& paint, const wave_box& box, int32_t channel, float top, float height );

	void views_wave_draw_marks ( shell& made, graphics::canvas& paint, const wave_box& box );

	cutting_grip views_wave_grip ( const shell& made, const wave_box& box, float px, float py );

	void views_wave_drag ( shell& made, const wave_box& box );

	void views_wave_drop ( shell& made );

	void views_wave_zoom ( shell& made, const wave_box& box, double times, float px );

	void views_wave_pointer ( shell& made, const wave_box& box );

}