#include "tests/bit_tools/bit_tools.h"

void tests::bits_put ( bit_writer& into, uint64_t value, int32_t bits ) {

	for ( int32_t bit = bits - 1; bit >= 0; bit-- ) {

		into.held = into.held << 1 | ( value >> bit & 1 );

		if ( ++into.count == 8 ) {

			into.bytes.push ( static_cast < uint8_t > ( into.held ) );
			into.count = 0;

		}

	}

}