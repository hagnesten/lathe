#pragma once

#include "code/compile/front/unit/unit.h"

#define BASES_ENTRY 4

namespace code {

	void bases_collect ( translation& t, int32_t record_index );

	void bases_place ( translation& t, int32_t record_index, int64_t& size, int32_t& align );

	void bases_find_vbptrs ( translation& t, int32_t record_index, int32_t holder, int64_t offset );

	int64_t bases_vbase_offset ( const translation& t, int32_t record_index, int32_t vbase );

	int32_t bases_vbtable ( translation& t, int32_t record_index, int32_t k );

	int32_t bases_vbase_distance ( translation& t, int32_t address, int32_t holder, int32_t vbase );

	int32_t bases_vbase_address ( translation& t, int32_t address, int32_t holder, int32_t vbase );

	int32_t bases_address ( translation& t, int32_t address, int32_t derived, int32_t base );

	void bases_store_vbptrs ( translation& t, int32_t address, int32_t record_index );

}