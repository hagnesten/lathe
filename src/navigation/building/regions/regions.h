#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "navigation/building/openings/openings.h"

#define REGIONS_NONE 0
#define REGIONS_BORDER 0x8000
#define REGIONS_MIXED 0xFFFF

namespace navigation {

	struct region_sweep {

		int32_t below = REGIONS_NONE;
		int32_t samples = 0;
		int32_t id = REGIONS_NONE;

	};

	int32_t regions_build ( open_field& field, int32_t least_area );

	void regions_border ( open_field& field );

	void regions_sweep ( open_field& field, int32_t& next );

	void regions_islands ( open_field& field, int32_t least_area );

	int32_t regions_renumber ( open_field& field );

	bool regions_inside ( const open_field& field, int32_t x, int32_t z );

}