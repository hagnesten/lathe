#include "image/blocks/bits/bits.h"
#include "stock/essentials/endian/endian.h"

image::block_bits::block_bits ( const uint8_t* block ) {

	low = stock::read_le64 ( block );
	high = stock::read_le64 ( block + 8 );

}

uint32_t image::block_bits::take ( int32_t count ) {

	uint32_t value = static_cast < uint32_t > ( low & ( ( 1ull << count ) - 1 ) );

	if ( count > 0 ) {

		low = ( low >> count ) | ( high << ( 64 - count ) );
		high >>= count;

	}

	return value;

}