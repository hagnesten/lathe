#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define MEASURE_SNAP 10.0f
#define MEASURE_DOT 7.0f

namespace workshop {

	bool views_measure_space ( shell& made, const world::world& in, const handle_view& view, bool over );

	bool views_measure_flat ( shell& made, float x, float y, float width, float height, bool over );

	bool views_measure_click ( shell& made );

	void views_measure_draw ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height );

	bool views_measure_screen ( const shell& made, const double* point, float x, float y, float width, float height, float& sx, float& sy );

	void views_measure_dot ( const shell& made, graphics::canvas& paint, float x, float y );

}