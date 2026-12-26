#pragma once

#include "graphics/baked/baking/baking.h"
#include "graphics/baked/shapes/shapes.h"
#include "jobs/loops/loops.h"
#include "jobs/pool/pool.h"
#include "stock/containers/list/list.h"
#include "stock/essentials/integers/integers.h"
#include "stock/math/vectors/vectors.h"

#define DOTTING_SIDES 6
#define DOTTING_WORDS 7
#define DOTTING_GRIDS_MOST 16
#define DOTTING_POINTS_MOST 65536
#define DOTTING_LEAST_APART 0.1f
#define DOTTING_COARSER 1.1f
#define DOTTING_PROBES 64
#define DOTTING_BEHIND 0.25f
#define DOTTING_LEAST_RAYS 64
#define DOTTING_TURN 2.39996323f
#define DOTTING_WALL_BITS 5
#define DOTTING_WALL_OPEN 31
#define DOTTING_DEAD 0x40000000u
#define DOTTING_ROW_FLOATS 20

namespace graphics {

	struct bake_dots {

		baking* work = nullptr;

		void operator ( ) ( const jobs::piece& part ) const;

	};

	void dotting_count ( stock::vector3 size, float apart, int32_t* count );

	int64_t dotting_points ( const baked_grid& grid );

	stock::vector3 dotting_way ( const baked_grid& grid, int32_t axis );

	float dotting_apart ( const baked_grid& grid, int32_t axis );

	stock::vector3 dotting_place ( const baked_grid& grid, const double* origin, int64_t number );

	void dotting_lay ( baking& work );

	void dotting_gather ( baking& work, const baked_grid& grid, int64_t number );

	uint32_t dotting_walls ( const baking& work, const baked_grid& grid, stock::vector3 at, stock::random_state& random );

	bool dotting_buried ( const baking& work, stock::vector3 at, stock::random_state& random );

	void dotting_make ( baking& work, jobs::pool& on );

	int64_t dotting_bytes ( const stock::list < baked_grid >& grids );

	void dotting_write ( const stock::list < baked_grid >& grids, int64_t corners, const double* origin, float strength, float* into );

}