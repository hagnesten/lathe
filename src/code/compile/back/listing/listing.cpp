#include "code/compile/back/listing/listing.h"
#include "code/compile/back/x64/x64_listing/x64_listing.h"

bool code::listing_assemble ( ir_module& module, const stock::text& letters, const stock::list < listing_binding >& bindings, bool bound, encode_output& out, stock::writer& why ) {

	return x64_listing_assemble ( module, letters, bindings, bound, out, why );

}

int32_t code::listing_register ( os::processor_kind, const stock::text& name, uint8_t& width ) {

	return x64_listing_register ( name, width );

}