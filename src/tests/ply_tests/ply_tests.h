#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/ply/layout/layout.h"

#define PLY_ROUNDS 4000

namespace tests {

	void ply_put ( stock::list < uint8_t >& out, models::ply_form form, int32_t type, double value );

	void ply_bench ( stock::list < uint8_t >& out, models::ply_form form );

	bool ply_open_words ( const char* words, models::model& out, stock::text& why );

	void ply_forms_read_the_same ( check& report );

	void ply_colors_blend_across_a_triangle ( check& report );

	void ply_reads_pictures_strips_and_face_colors ( check& report );

	void ply_refuses_mistakes ( check& report );

	void ply_survives_damage ( check& report );

	void ply_tests ( suite& into );

}