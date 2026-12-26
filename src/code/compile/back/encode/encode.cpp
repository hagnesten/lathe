#include "code/compile/back/encode/encode.h"

void code::encode_byte ( encode_output& out, uint8_t value ) {

	out.bytes.push ( value );

}

void code::encode_value ( encode_output& out, int64_t value, int32_t size ) {

	for ( int32_t i = 0; i < size; i++ )
		out.bytes.push ( static_cast < uint8_t > ( ( static_cast < uint64_t > ( value ) >> ( i * 8 ) ) & 0xFF ) );

}