#pragma once

#include "tests/suite/suite.h"
#include "ship/player/player.h"
#include "image/picture/picture.h"

namespace tests {

	world::entity glean_find ( const world::world& in, const char* type );

	bool glean_tally ( const world::world& in, int32_t& taken, int32_t& left );

	void glean_ships_and_gathers ( check& report );

	int32_t glean_writing_rows ( const image::picture& seen );

	void glean_writing_grows_with_the_view ( check& report );

	void glean_tests ( suite& into );

}