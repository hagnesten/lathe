#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "sim/voxels/chunks/chunks.h"

namespace sim {

	struct fill_model {

		const stock::vector3* points = nullptr;
		const int32_t* corners = nullptr;
		const uint8_t* kinds = nullptr;
		int32_t faces = 0;
		stock::vector3 low;
		float cell = 0.1f;

	};

	struct fill_cross {

		int32_t row = 0;
		float x = 0.0f;
		int32_t way = 0;
		uint8_t kind = 0;

	};

	double filling_side ( stock::vector3 a, stock::vector3 b, double y, double z );

	void filling_face ( const fill_model& of, int32_t face, chunk_place cells, stock::list < fill_cross >& out );

	void filling_cross ( const fill_model& of, chunk_place cells, stock::list < fill_cross >& out );

	int32_t filling_shut ( stock::list < fill_cross >& crosses );

	bool filling_build ( const fill_model& of, chunk_place cells, stock::list < uint8_t >& bytes, int32_t& open );

}