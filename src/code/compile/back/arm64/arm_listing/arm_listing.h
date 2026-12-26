#pragma once

#include "code/compile/back/listing/listing.h"
#include "code/compile/back/arm64/arm_encode/arm_encode.h"

namespace code {

	bool arm_listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, encode_output& out, stock::writer& why );

	int32_t arm_listing_register ( const stock::text& name, uint8_t& width );

}