#pragma once

#include "code/compile/middle/ir/ir.h"

namespace code {

	struct pinning_state {

		ir_function* into = nullptr;
		stock::list < int32_t > homes;

	};

	bool pinning_travels ( const ir_function& from, int32_t value, int32_t block );

	void pinning_find ( pinning_state& s );

	int32_t pinning_read ( pinning_state& s, int32_t value, int32_t block );

	void pinning_leave ( pinning_state& s, int32_t block, const stock::list < int32_t >& next );

	void pinning_block ( pinning_state& s, int32_t block );

	void pinning_run ( ir_function& into );

}