#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"

#define TDS_ROUNDS 2000

namespace tests {

	int32_t tds_begin ( stock::list < uint8_t >& out, int32_t kind );

	void tds_end ( stock::list < uint8_t >& out, int32_t from );

	void tds_word ( stock::list < uint8_t >& out, const char* word );

	void tds_reals ( stock::list < uint8_t >& out, const float* values, int32_t count );

	void tds_bench ( stock::list < uint8_t >& out );

	void tds_reads_meshes_and_materials ( check& report );

	void tds_smooths_by_groups ( check& report );

	void tds_survives_damage ( check& report );

	void tds_tests ( suite& into );

}