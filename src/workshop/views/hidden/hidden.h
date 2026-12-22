#pragma once

#include "graphics/canvas/canvas.h"
#include "workshop/shell/shell.h"

#define HIDDEN_NAME_WIDTH 40.0f
#define HIDDEN_ROOM 1.15
#define HIDDEN_REACH 2.0
#define HIDDEN_MARK_SHARE 0.04f

namespace workshop {

	void views_hidden ( shell& made, bool narrow );

	void views_hidden_picture ( void* given, graphics::canvas& paint, float x, float y, float width, float height );

	void views_hidden_corners ( const net::sight_wall& wall, double* out );

}