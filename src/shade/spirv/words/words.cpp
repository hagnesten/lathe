#include "shade/spirv/words/words.h"
#include "stock/memory/bytes/bytes.h"

uint32_t shade::spirv_words::id ( ) {

	return bound++;

}

void shade::spirv_words::begin ( uint32_t code ) {

	open = words.count ( );
	words.push ( code );

}

void shade::spirv_words::put ( uint32_t word ) {

	words.push ( word );

}

void shade::spirv_words::put_text ( const char* text ) {

	uint32_t word = 0;
	int32_t at = 0;

	for ( ;; ) {

		uint8_t letter = static_cast < uint8_t > ( text [ at ] );

		word |= static_cast < uint32_t > ( letter ) << ( ( at % 4 ) * 8 );
		at++;

		if ( at % 4 == 0 ) {

			words.push ( word );
			word = 0;

		}

		if ( letter == 0 )
			break;

	}

	if ( at % 4 != 0 )
		words.push ( word );

}

void shade::spirv_words::end ( ) {

	uint32_t count = static_cast < uint32_t > ( words.count ( ) - open );

	words [ open ] = ( count << 16 ) | ( words [ open ] & 0xFFFFu );
	open = -1;

}

void shade::spirv_words::module ( stock::list < uint32_t >& out ) const {

	out.clear ( );
	out.push ( SPIRV_MAGIC );
	out.push ( SPIRV_VERSION_1_5 );
	out.push ( 0 );
	out.push ( bound );
	out.push ( 0 );

	for ( uint32_t word : words )
		out.push ( word );

}

uint32_t shade::spirv_float_bits ( float value ) {

	uint32_t bits = 0;

	stock::bytes_copy ( &bits, &value, 4 );

	return bits;

}