#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"
#include "sim/voxels/chunks/chunks.h"

#define SEEKING_NEVER 1.0e30f

namespace sim {

	struct seek_hit {

		chunk_place cell;
		float distance = 0.0f;
		uint32_t kind = 0;
		int32_t axis = -1;
		int32_t side = 0;

	};

	struct seek_walk {

		int32_t at [ 3 ] = { };
		int32_t step [ 3 ] = { };
		float next [ 3 ] = { };
		float each [ 3 ] = { };
		float distance = 0.0f;
		int32_t axis = -1;

	};

	seek_walk seeking_start ( const float* from, const float* along, float distance, int32_t axis, float side, const int32_t* low, const int32_t* high );

	void seeking_step ( seek_walk& walk );

	bool seeking_enter ( const float* from, const float* along, const float* size, float most, float& distance, int32_t& axis );

	bool seeking_chunk ( const chunk_grid& of, const float* from, const float* along, float most, const seek_walk& outer, seek_hit& out );

	bool seeking_ray ( const chunk_grid& of, stock::vector3 from, stock::vector3 along, float most, seek_hit& out );

}