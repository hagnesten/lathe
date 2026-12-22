#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define CUBE_LEAST 2
#define CUBE_MOST 65
#define CUBE_CURVE_MOST 65536
#define CUBE_FROM_CURVE 33

namespace image {

	struct cube_table {

		int32_t size = 0;
		float least [ 3 ] = { 0.0f, 0.0f, 0.0f };
		float most [ 3 ] = { 1.0f, 1.0f, 1.0f };
		stock::list < float > colors;
		stock::text problem;

	};

	bool cube_fail ( cube_table& out, int32_t line, const char* why );

	int32_t cube_numbers ( const char* letters, int32_t size, float* into, int32_t most );

	bool cube_read ( const char* letters, int32_t size, cube_table& out );

	void cube_from_curve ( cube_table& out, int32_t points );

}