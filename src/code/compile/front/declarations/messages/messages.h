#pragma once

#include "code/compile/front/unit/unit.h"

namespace code {

	bool messages_ask ( translation& t, int32_t start, const char* word, int64_t size, ir_symbol& out );

	void messages_read ( translation& t, bool wanted, stock::text& out );

}