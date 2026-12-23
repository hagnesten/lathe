#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/forms/space/space.h"
#include "models/forms/facing/facing.h"
#include "models/gathering/gathering.h"
#include "models/model/model.h"

#define FORM_FAR_AWAY 10000.0
#define FORM_PIECES_MOST 65536
#define FORM_CORNERS_MOST 16777216
#define FORM_NO_LOOK -1
#define FORM_REACH_SHARE 0.0005
#define FORM_REACH_LEAST 1.0e-9

namespace models {

	struct form_patch {

		int32_t look = FORM_NO_LOOK;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct form_shape {

		stock::list < form_point > points;
		stock::list < form_point > normals;
		stock::list < int32_t > triangles;
		stock::list < form_patch > patches;

	};

	struct form_piece {

		stock::text name;
		int32_t parent = -1;
		int32_t shape = -1;
		int32_t look = FORM_NO_LOOK;
		form_frame frame;

	};

	struct form_weave {

		stock::list < gathered_look > looks;
		stock::list < form_shape > shapes;
		stock::list < form_piece > pieces;
		double unit = 1.0;
		int64_t corners = 0;

	};

	int32_t form_look ( form_weave& in, const stock::text& name, const float* color );

	bool form_shape_add ( form_weave& in, form_shape& shape, const form_mesh& mesh, int32_t look );

	bool form_build ( const form_weave& in, model& out, stock::text& why );

	form_point form_risen ( const form_point& from );

	stock::matrix4 form_matrix ( const form_frame& frame, double unit );

	void form_shape_reach ( const form_shape& shape, const form_frame& frame, form_point& low, form_point& high );

	bool form_piece_build ( const form_weave& in, int32_t piece, const form_point& middle, model& out, stock::text& why );

}