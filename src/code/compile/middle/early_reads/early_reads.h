#pragma once

#include "code/compile/middle/ir/ir.h"

#define EARLY_READS_MOST_ROUNDS 4
#define EARLY_READS_MOST_BETWEEN 8

namespace code {

	bool early_reads_run ( ir_function& into );

	bool early_reads_block ( ir_function& into, const stock::list < int32_t >& uses, const stock::list < stock::list < int32_t > >& predecessors, int32_t block );

	bool early_reads_follows ( const ir_function& from, const stock::list < stock::list < int32_t > >& predecessors, int32_t first, int32_t last );

	bool early_reads_fits ( const ir_function& from, int32_t address );

	bool early_reads_is_local ( const ir_function& from, int32_t address );

	void early_reads_move ( ir_function& into, int32_t read );

}