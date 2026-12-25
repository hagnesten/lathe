#pragma once

#include "workshop/shell/shell.h"
#include "workshop/bending/bending.h"

#define CURVE_TALL 96.0f
#define CURVE_INSET 6.0f
#define CURVE_POINT 4.0f
#define CURVE_REACH 8.0f
#define CURVE_STEPS 64
#define CURVE_LINES 4

namespace workshop {

	struct curve_box {

		float x = 0.0f;
		float y = 0.0f;
		float width = 0.0f;
		float height = 0.0f;
		float top = 1.0f;
		float bottom = 0.0f;

		float across ( float at ) const;

		float down ( float level ) const;

		float level ( float down ) const;

	};

	curve_box views_curve_box ( const world::curve& from, float x, float y, float width, float height );

	void views_curve_draw ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	int32_t views_curve_shown ( shell& made, const world::curve& shown, int32_t selected );

	int32_t views_curve_small ( shell& made, const world::curve& shown, bool open );

	int32_t views_curve_nearest ( const world::curve& from, const curve_box& box, float x, float y );

	int32_t views_curve_graph ( shell& made, const char* key, world::curve& edited );

	int32_t views_curve_key ( shell& made, const char* key, world::curve& edited, bool led = true );

}