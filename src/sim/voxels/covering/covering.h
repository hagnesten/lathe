#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sim/voxels/chunks/chunks.h"

namespace sim {

	struct cover_box {

		chunk_place low;
		chunk_place high;

	};

	bool covering_clear ( const uint16_t* rows, int32_t y, int32_t z, int32_t deep, uint32_t mask );

	void covering_chunk ( const chunk_grid& of, int32_t slot, stock::list < cover_box >& out );

}