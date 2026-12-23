#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/forms/space/space.h"
#include "models/forms/facing/facing.h"
#include "models/forms/weaving/weaving.h"

#define FORM_SEW_WORK 16777216
#define FORM_SEW_CLOSE 4.0e-7
#define FORM_SHEET_CLOSE 2.0e-5

namespace models {

	struct form_stitch {

		int32_t spot = 0;
		double along = 0.0;

	};

	struct form_seams {

		stock::list < form_point > spots;
		stock::list < int32_t > next;
		stock::table < uint64_t, int32_t > cells;
		stock::list < int32_t > corners;
		stock::table < uint64_t, int32_t > edges;
		stock::list < int32_t > loose;
		double close = 0.0;
		double share = FORM_SEW_CLOSE;
		bool thin = false;

	};

	bool form_sew ( form_mesh& mesh );

	int32_t form_sheets ( const form_shape& shape, int32_t first_point, int32_t first_triangle );

	stock::text form_told ( int64_t sheets, int64_t missed, int64_t uncut );

	bool form_seams_open ( form_seams& in, const stock::list < form_point >& points, const stock::list < int32_t >& triangles );

	int32_t form_seam_root ( stock::list < int32_t >& roots, int32_t spot );

	uint64_t form_seam_cell ( int64_t x, int64_t y, int64_t z );

	int32_t form_seam_spot ( form_seams& in, const form_point& point );

	uint64_t form_seam_edge ( int32_t from, int32_t to );

	bool form_seam_flat ( const int32_t* spots );

	bool form_seam_thin ( const form_seams& in, const int32_t* spots );

	void form_seam_count ( form_seams& in, const stock::list < int32_t >& triangles );

	void form_seam_stitches ( const form_seams& in, int32_t from, int32_t to, stock::list < form_stitch >& out );

	form_corner form_seam_between ( const form_corner& from, const form_corner& to, const form_point& point, double along );

	void form_seam_fill ( const form_seams& in, const form_corner* corners, const int32_t* spots, form_mesh& out );

}