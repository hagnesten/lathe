#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define LEARNING_ROUNDS 1500
#define LEARNING_STEP 0.02f
#define LEARNING_KEEP_SLOPE 0.9f
#define LEARNING_KEEP_SIZE 0.999f
#define LEARNING_SMALL 0.00000001f

namespace animation {

	struct learning_net {

		int32_t hidden = 0;
		int32_t outputs = 0;
		stock::list < float > values;

	};

	void learning_start ( learning_net& of, int32_t hidden, int32_t outputs, uint64_t seed );

	float learning_slopes ( const learning_net& of, const stock::list < float >& inputs, const stock::list < float >& wanted, int32_t count, stock::list < float >& out );

	float learning_run ( learning_net& of, const stock::list < float >& inputs, const stock::list < float >& wanted, int32_t count, int32_t rounds );

}