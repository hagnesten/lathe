#pragma once

#include "code/compile/front/unit/unit.h"
#include "code/compile/front/declarations/declarators/declarators.h"

namespace code {

	bool counted_reads ( translation& t, int64_t& length );

	bool counted_is_fixed ( translation& t );

	bool counted_is ( const translation& t, int32_t type );

	void counted_store ( translation& t, int32_t index );

	void counted_settle ( translation& t, int32_t type );

	int32_t counted_size ( translation& t, int32_t type );

	void counted_clear ( translation& t, int32_t room, int32_t size );

	bool counted_local ( translation& t, const declarator& named, int32_t type, int32_t& made );

}