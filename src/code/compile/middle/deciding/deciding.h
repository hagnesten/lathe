#pragma once

#include "code/compile/middle/ir/ir.h"

#define DECIDING_MOST 2

namespace code {

	int32_t deciding_end ( const ir_function& from, const stock::list < stock::list < int32_t > >& predecessors, int32_t side );

	bool deciding_fits ( const ir_function& from, int32_t next, int32_t by_yes, int32_t by_no );

	void deciding_join ( ir_function& into, int32_t block, int32_t next, int32_t by_yes, int32_t by_no );

	void deciding_drop ( ir_function& into, int32_t block, int32_t side );

	bool deciding_run ( ir_function& into );

}