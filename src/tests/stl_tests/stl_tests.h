#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

#define STL_ROUNDS 2000

namespace tests {

	void stl_face_put ( stock::list < uint8_t >& out, const float* points, int32_t mark );

	void stl_bench ( stock::list < uint8_t >& out, const char* head, int32_t first, int32_t second );

	void stl_reads_both_forms ( check& report );

	void stl_reads_colors ( check& report );

	void stl_refuses_mistakes_and_survives_damage ( check& report );

	void stl_tests ( suite& into );

}