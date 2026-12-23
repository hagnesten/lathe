#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

#define LAYERS_TEXT_MOST 260.0f

namespace workshop {

	void views_layers ( shell& made );

	void views_layers_adding ( shell& made );

	void views_layers_row ( shell& made, const world::world& in, int32_t type );

}