#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "world/world/world.h"
#include "workshop/shell/shell.h"

#define SCENING_ROWS 2
#define SCENING_WIDTH 200.0f

namespace workshop {

	void views_scening_groups ( shell& made, const world::world& in, const stock::list < world::entity >& shown, bool tree );

	bool views_scening_header ( shell& made, uint32_t scene, int32_t entities, int32_t index );

	void views_scening_menu ( shell& made );

}