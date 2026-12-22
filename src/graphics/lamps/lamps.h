#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LAMPS_ACROSS 24
#define LAMPS_DOWN 14
#define LAMPS_DEEP 32
#define LAMPS_CELLS ( LAMPS_ACROSS * LAMPS_DOWN * LAMPS_DEEP )
#define LAMPS_NEAR 0.5f
#define LAMPS_LISTED_MOST 1048576

namespace graphics {

	struct mesh_lamp;

	struct lamp_grid {

		float ahead [ 4 ] = { };
		float columns [ LAMPS_ACROSS + 1 ] [ 5 ] = { };
		float rows [ LAMPS_DOWN + 1 ] [ 5 ] = { };
		float edges [ LAMPS_DEEP + 1 ] = { };
		bool flat = false;
		float start = 0.0f;
		float steps = 0.0f;
		stock::list < int32_t > touched;
		stock::list < int32_t > ends;
		stock::list < int32_t > starts;
		stock::list < int32_t > listed;

	};

	void lamps_plane ( const float* view_projection, int32_t axis, float at, float* out );

	bool lamps_beside ( const float* planes, const float* place, float reach );

	void lamps_touch ( lamp_grid& grid, const mesh_lamp& lamp );

	void lamps_sort ( const float* view_projection, const float* eye, const stock::list < mesh_lamp >& lamps, lamp_grid& grid );

	int64_t lamps_bytes ( const lamp_grid& grid );

	void lamps_write ( const lamp_grid& grid, float* out );

}