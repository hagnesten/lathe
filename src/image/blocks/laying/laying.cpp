#include "image/blocks/laying/laying.h"
#include "stock/memory/bytes/bytes.h"

void image::laid_bits::put ( uint32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++, at++ )
		halves [ at >> 6 ] |= static_cast < uint64_t > ( value >> i & 1u ) << ( at & 63 );

}

void image::laid_bits::close ( uint8_t* to ) const {

	stock::bytes_copy ( to, halves, 16 );

}