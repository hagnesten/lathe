#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define OVERLAYING_MARGIN 8.0f
#define OVERLAYING_SYSTEMS 3

namespace workshop {

	void overlaying_left ( const tools::summary_frames& seen, stock::list < stock::text >& out );

	int32_t overlaying_lines ( const shell& made, float share, stock::list < stock::text >& out );

	void overlaying_count ( stock::writer& out, double value );

	void overlaying_draw ( const shell& made, graphics::canvas& paint, float right, float y );

}