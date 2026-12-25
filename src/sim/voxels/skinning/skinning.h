#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "sim/voxels/chunks/chunks.h"

#define SKINNING_SHIFT 11
#define SKINNING_GROUP 4

namespace sim {

	struct skin_quad {

		int32_t low [ 3 ] = { };
		int32_t wide = 1;
		int32_t tall = 1;
		int32_t axis = 0;
		int32_t side = 1;
		uint32_t kind = 0;

	};

	struct skin_mesh {

		stock::list < stock::vector3 > points;
		stock::list < int32_t > corners;
		stock::list < uint8_t > kinds;

	};

	uint32_t skinning_shown ( const chunk_grid& of, const int32_t* cell, int32_t axis, int32_t side );

	void skinning_chunk ( const chunk_grid& of, int32_t slot, stock::list < skin_quad >& out );

	uint64_t skinning_key ( const int32_t* at );

	void skinning_quad_corners ( const skin_quad& of, int32_t out [ 4 ] [ 3 ] );

	void skinning_keys ( const stock::list < skin_quad >& of, stock::list < uint64_t >& out );

	bool skinning_has ( const stock::list < uint64_t >& keys, uint64_t key );

	void skinning_join ( const stock::list < skin_quad >& of, float cell, skin_mesh& out );

	chunk_place skinning_groups ( const chunk_grid& of );

	void skinning_marks ( const chunk_grid& of, stock::list < uint64_t >& out );

	void skinning_changed ( const stock::list < uint64_t >& was, const stock::list < uint64_t >& now, stock::list < int32_t >& out );

	uint64_t skinning_layer ( const chunk_grid& of, int32_t slot, int32_t axis, int32_t at );

	uint64_t skinning_group_key ( const chunk_grid& of, const stock::list < uint64_t >& marks, chunk_place group );

	void skinning_group ( const chunk_grid& of, chunk_place group, float cell, skin_mesh& out );

	void skinning_build ( const chunk_grid& of, float cell, skin_mesh& out );

}