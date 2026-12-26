#pragma once

#include "code/compile/back/encode/encode.h"
#include "code/compile/middle/ir/ir.h"

namespace code {

	struct listing_binding {

		stock::text name;
		machine_operand operand;

	};

	bool listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why );

	int32_t listing_register ( os::processor_kind processor, const stock::text& name, uint8_t& width );

}