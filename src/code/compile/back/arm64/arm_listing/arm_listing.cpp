#include "code/compile/back/arm64/arm_listing/arm_listing.h"

bool code::arm_listing_assemble ( ir_module&, const stock::text&, const stock::list < listing_binding >&, encode_output&, stock::writer& why ) {

	why.add ( "assembly for ARM64 is not known yet" );

	return false;

}

int32_t code::arm_listing_register ( const stock::text&, uint8_t& ) {

	return -1;

}