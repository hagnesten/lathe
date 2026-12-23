#pragma once
#include "code/compile/front/unit/unit.h"

#define HIDDEN_OFFSETS_SIZE 4

namespace code {

	void hidden_offsets_find ( translation& t, int32_t record_index );

	bool hidden_offsets_overrides ( const translation& t, int32_t record_index, int32_t vbase );

	bool hidden_offsets_introduced ( const translation& t, int32_t holder, int32_t function_index );

	void hidden_offsets_store ( translation& t, int32_t address, int32_t record_index );

	hidden_reach hidden_offsets_reach ( const translation& t, int32_t record_index, int32_t k, int32_t overrider, int64_t& adjust );

	int32_t hidden_offsets_moved ( translation& t, int32_t self, const hidden_reach& reach );

}