#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "models/lands/plans/plans.h"
#include "models/lands/surveys/surveys.h"
#include "models/model/model.h"

#define LAND_CELLS_MOST 1024
#define LAND_WHOLE_ERROR 1000000.0f
#define LAND_SKIRT 0.05f
#define LAND_MATERIAL "Ground"

namespace models {

	struct land_shape {

		const land_plan& plan;
		const land_survey& ground;
		model& out;
		int32_t tile [ 2 ] = { };
		int32_t cells = 0;
		float from [ 2 ] = { };
		float wide [ 2 ] = { };
		stock::list < float > heights;
		stock::list < float > errors;
		stock::list < int32_t > places;

	};

	bool lands_load ( const stock::text& path, model& out, stock::text& why );

	bool lands_file ( const stock::text& path, land_plan& out, stock::text& why );

	void lands_side_files ( const stock::text& path, stock::list < stock::text >& out );

	bool lands_rests_on ( const stock::text& full, const stock::text& changed );

	bool lands_shape ( land_shape& work, stock::text& why );

	void lands_corners ( int32_t triangle, int32_t cells, int32_t ( &a ) [ 2 ], int32_t ( &b ) [ 2 ] );

	void lands_errors ( land_shape& work );

	void lands_split ( land_shape& work, int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t cx, int32_t cy );

	void lands_put ( land_shape& work, const int32_t ( &corners ) [ 3 ] [ 2 ] );

	void lands_skirt ( land_shape& work, const int32_t ( &a ) [ 2 ], const int32_t ( &b ) [ 2 ] );

	uint32_t lands_point ( land_shape& work, int32_t column, int32_t row );

	void lands_across ( const land_shape& work, int32_t column, int32_t row, float ( &out ) [ 2 ] );

	bool lands_hole ( const land_shape& work, float column, float row );

}