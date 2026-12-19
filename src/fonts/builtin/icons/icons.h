#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"
#include "fonts/writing/builder/builder.h"

#define ICONS_UNITS 2048
#define ICONS_GRID 16.0
#define ICONS_HALF 0.5
#define ICONS_ROUND_STEP 0.7853981633974483
#define ICONS_END 0
#define ICONS_GLYPH 1
#define ICONS_LINE 2
#define ICONS_PATH 3
#define ICONS_LOOP 4
#define ICONS_RING 5
#define ICONS_DISC 6
#define ICONS_FRAME 7
#define ICONS_BEND 8
#define ICONS_RAYS 9
#define ICONS_GEAR 10

namespace fonts {

	struct icons_pen {

		font_builder* font = nullptr;
		int32_t glyph = 0;
		stock::list < builder_point > points;

	};

	extern const float icons_program [ ];

	bool icons_font_bytes ( stock::list < uint8_t >& out );

	bool icons_font_open ( stock::list < uint8_t >& bytes, face& out );

	void icons_codes ( stock::list < uint32_t >& out );

	int32_t icons_size ( int32_t op, const float* given );

	void icons_step ( icons_pen& pen, int32_t op, const float* given );

	builder_point icons_point ( double x, double y, bool on );

	void icons_arc_points ( stock::list < builder_point >& out, double x, double y, double radius, double from, double to );

	void icons_close ( icons_pen& pen, bool hole );

	void icons_capsule ( icons_pen& pen, double ax, double ay, double bx, double by );

	void icons_circle ( icons_pen& pen, double x, double y, double radius, bool hole );

	void icons_rounded ( icons_pen& pen, double x, double y, double width, double height, double radius, bool hole );

	void icons_bend ( icons_pen& pen, double x, double y, double radius, double from, double to );

}