#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "sim/voxels/chunks/chunks.h"

#define CARVING_FINE 256
#define CARVING_AXIS_SHIFT 14
#define CARVING_SHARE_SHIFT 16
#define CARVING_ALL 0xFFFFFFFFu
#define CARVING_REACH ( CHUNKS_MOST * CHUNKS_SIDE * CARVING_FINE * 4 )

namespace sim {

	enum class carve_form : uint8_t {

		BALL,
		BOX,
		CAPSULE

	};

	struct carve_shape {

		carve_form form = carve_form::BALL;
		int32_t at [ 3 ] = { };
		int32_t to [ 3 ] = { };
		int32_t radius = CARVING_FINE;
		int32_t half [ 3 ] = { CARVING_FINE, CARVING_FINE, CARVING_FINE };
		int32_t axes [ 3 ] [ 3 ] = { { 1 << CARVING_AXIS_SHIFT, 0, 0 }, { 0, 1 << CARVING_AXIS_SHIFT, 0 }, { 0, 0, 1 << CARVING_AXIS_SHIFT } };
		uint32_t power = CARVING_ALL;

	};

	struct carve_tally {

		int32_t gone [ CHUNKS_STORED ] = { };
		int32_t count = 0;
		int64_t sum [ 3 ] = { };
		stock::list < int32_t > slots;

	};

	int32_t carving_fine ( float cells );

	carve_shape carving_ball ( stock::vector3 at, float radius, uint32_t power = CARVING_ALL );

	carve_shape carving_capsule ( stock::vector3 at, stock::vector3 to, float radius, uint32_t power = CARVING_ALL );

	carve_shape carving_box ( stock::vector3 at, const stock::vector3* axes, stock::vector3 half, uint32_t power = CARVING_ALL );

	void carving_reach ( const carve_shape& of, chunk_place& low, chunk_place& high );

	uint32_t carving_share ( const carve_shape& of, int32_t x, int32_t y, int32_t z );

	bool carving_block ( stock::list < uint8_t >& bytes, chunk_place cells, uint32_t kind );

	bool carving_within ( const chunk_grid& of, chunk_place cells );

	bool carving_fit ( stock::list < uint8_t >& bytes, chunk_place cells );

	bool carving_grow ( stock::list < uint8_t >& bytes, const carve_shape& with );

	bool carving_cut ( chunk_grid& of, const carve_shape& with, const uint32_t* strengths, carve_tally& out );

	bool carving_fill ( chunk_grid& of, const carve_shape& with, uint32_t kind, chunk_place cells, carve_tally& out );

	bool carving_paint ( chunk_grid& of, const carve_shape& with, uint32_t kind, carve_tally& out );

	template < typename changes > bool carving_each ( chunk_grid& of, const carve_shape& with, changes&& change, carve_tally& out ) {

		chunk_place low;
		chunk_place high;

		carving_reach ( with, low, high );
		low = { low.x > 0 ? low.x : 0, low.y > 0 ? low.y : 0, low.z > 0 ? low.z : 0 };
		high.x = high.x < of.head->across * CHUNKS_SIDE ? high.x : of.head->across * CHUNKS_SIDE - 1;
		high.y = high.y < of.head->up * CHUNKS_SIDE ? high.y : of.head->up * CHUNKS_SIDE - 1;
		high.z = high.z < of.head->deep * CHUNKS_SIDE ? high.z : of.head->deep * CHUNKS_SIDE - 1;

		if ( low.x > high.x || low.y > high.y || low.z > high.z )
			return true;

		for ( int32_t cy = low.y / CHUNKS_SIDE; cy <= high.y / CHUNKS_SIDE; cy++ ) {

			for ( int32_t cz = low.z / CHUNKS_SIDE; cz <= high.z / CHUNKS_SIDE; cz++ ) {

				for ( int32_t cx = low.x / CHUNKS_SIDE; cx <= high.x / CHUNKS_SIDE; cx++ ) {

					int32_t slot = chunks_slot ( of, cx, cy, cz );
					chunk* held = nullptr;

					for ( int32_t cell = 0; cell < CHUNKS_CELLS; cell++ ) {

						int32_t x = cx * CHUNKS_SIDE + cell % CHUNKS_SIDE;
						int32_t z = cz * CHUNKS_SIDE + cell / CHUNKS_SIDE % CHUNKS_SIDE;
						int32_t y = cy * CHUNKS_SIDE + cell / CHUNKS_ROWS;

						if ( x < low.x || x > high.x || y < low.y || y > high.y || z < low.z || z > high.z )
							continue;

						const chunk* seen = chunks_stored ( of, slot );
						uint32_t was = seen ? seen->kinds [ cell ] : of.table [ slot ];
						uint32_t now = change ( was, x, y, z );

						if ( now == was )
							continue;

						if ( !held )
							held = chunks_unpack ( of, slot );

						if ( !held )
							return false;

						chunks_put ( of, *held, cell, now );
						out.gone [ was ]++;
						out.count++;
						out.sum [ 0 ] += x;
						out.sum [ 1 ] += y;
						out.sum [ 2 ] += z;

					}

					if ( !held )
						continue;

					chunks_settle ( of, slot );
					out.slots.push ( slot );

				}

			}

		}

		return true;

	}

}