#pragma once

#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

#define PUFFS_SIZE 64
#define PUFFS_LEVELS 4096

namespace graphics {

	uint32_t puffs_mixed ( int32_t x, int32_t y, int32_t z, uint32_t seed );

	float puffs_slope ( uint32_t mixed, float x, float y, float z );

	float puffs_rolling ( const stock::vector3& at, int32_t cells, uint32_t seed );

	float puffs_lumps ( const stock::vector3& at, int32_t cells, const stock::list < stock::vector3 >& middles );

	void puffs_middles ( int32_t cells, uint32_t seed, stock::list < stock::vector3 >& out );

	void puffs_even ( const stock::list < float >& from, int32_t height, int32_t channel, stock::list < uint8_t >& out );

	void puffs_fill ( stock::list < uint8_t >& out );

}