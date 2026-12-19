#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void views_layers ( shell& made );

	void views_layers_row ( shell& made, const world::world& in, int32_t type );

}