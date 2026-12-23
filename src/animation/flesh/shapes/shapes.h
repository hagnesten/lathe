#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define SHAPES_SWEEPS_MOST 64
#define SHAPES_DONE 0.000000000001
#define SHAPES_LEAST_PART 0.002

namespace animation {

	struct shapes_found {

		stock::list < stock::list < float > > moves;
		stock::list < stock::list < float > > turns;
		stock::list < stock::list < float > > amounts;

	};

	void shapes_spread ( stock::list < double >& square, int32_t size, stock::list < double >& vectors );

	void shapes_spread_pair ( stock::list < double >& square, int32_t size, stock::list < double >& vectors, int32_t p, int32_t q );

	void shapes_find ( const stock::list < stock::list < float > >& moves, const stock::list < stock::list < float > >& turns, int32_t most, shapes_found& out );

	void shapes_fit ( const shapes_found& of, const stock::list < float >& moves, float* out );

}