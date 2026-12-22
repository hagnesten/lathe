#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	void shared_root ( const translation& t, int32_t& value, int64_t& offset );

	shared_tables shared_now ( const translation& t );

	bool shared_known ( const translation& t, int32_t record_index, int32_t address );

	int32_t shared_value ( translation& t, int32_t record_index, int32_t address );

	void shared_open ( translation& t, int32_t record_index, int32_t address, int32_t value );

	shared_tables shared_enter ( translation& t, int32_t owner, int32_t base, int32_t address, int64_t offset );

	void shared_leave ( translation& t, const shared_tables& before );

	void shared_store ( translation& t, int32_t address, int32_t record_index );

}