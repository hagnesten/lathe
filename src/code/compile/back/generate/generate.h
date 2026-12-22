#pragma once

#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/assemble/assemble.h"
#include "stock/strings/writer/writer.h"

namespace code {

	struct generated_function {

		int32_t symbol = -1;
		assembled_function code;

	};

	struct generated_unit {

		stock::list < generated_function > functions;
		int32_t cookie_symbol = -1;
		int32_t failed = -1;

	};

	void generate_align_slots ( ir_function& into );

	bool generate_function ( ir_module& module, int32_t function_index, int32_t cookie_symbol, generated_function& out, stock::writer& why );

	bool generate_starts ( const ir_symbol& one );

	void generate_reach ( int32_t symbol, stock::list < int32_t >& reached, stock::list < uint8_t >& seen );

	bool generate_unit ( ir_module& module, generated_unit& out, stock::writer& why );

	int32_t generate_cookie ( ir_module& module );

}