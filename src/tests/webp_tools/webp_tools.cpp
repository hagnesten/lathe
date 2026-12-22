#include "tests/webp_tools/webp_tools.h"
#include "image/output/output.h"
#include "image/webp/tables/tables.h"
#include "stock/codecs/huffman/huffman.h"

void tests::webp_bits::put ( uint32_t value, int32_t count ) {

	for ( int32_t i = 0; i < count; i++, at++ ) {

		if ( at % 8 == 0 )
			bytes.push ( 0 );

		bytes [ at / 8 ] = static_cast < uint8_t > ( bytes [ at / 8 ] | ( value >> i & 1 ) << ( at % 8 ) );

	}

}

void tests::webp_bits::one_symbol ( int32_t symbol ) {

	put ( 1, 1 );
	put ( 0, 1 );
	put ( 1, 1 );
	put ( static_cast < uint32_t > ( symbol ), 8 );

}

void tests::webp_bits::four_symbols ( int32_t total, const int32_t* symbols ) {

	const uint32_t sizes [ 5 ] = { 0, 2, 1, 0, 2 };
	int32_t next = 0;

	put ( 0, 1 );
	put ( 1, 4 );

	for ( uint32_t size : sizes )
		put ( size, 3 );

	put ( 0, 1 );

	for ( int32_t i = 0; i < 4; i++ ) {

		int32_t zeros = symbols [ i ] - next;

		for ( ; zeros >= 11; zeros -= zeros < 138 ? zeros : 138 ) {

			put ( 3, 2 );
			put ( static_cast < uint32_t > ( ( zeros < 138 ? zeros : 138 ) - 11 ), 7 );

		}

		put ( 0, zeros );
		put ( 1, 2 );
		next = symbols [ i ] + 1;

	}

	put ( 0, total - next );

}

void tests::webp_bits::every_byte ( int32_t symbols ) {

	const uint32_t sizes [ 12 ] = { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 };

	put ( 0, 1 );
	put ( 8, 4 );

	for ( uint32_t size : sizes )
		put ( size, 3 );

	put ( 0, 1 );

	for ( int32_t i = 0; i < 256; i++ )
		put ( 0, 1 );

	for ( int32_t left = symbols - 256; left > 0; left -= 138 ) {

		put ( 1, 1 );
		put ( static_cast < uint32_t > ( ( left < 138 ? left : 138 ) - 11 ), 7 );

	}

}

void tests::webp_bits::every_channel ( ) {

	every_byte ( 280 );
	every_byte ( 256 );
	every_byte ( 256 );
	every_byte ( 256 );
	one_symbol ( 0 );

}

void tests::webp_bits::pixel ( uint32_t color ) {

	const int32_t shifts [ 4 ] = { 8, 16, 0, 24 };

	for ( int32_t shift : shifts )
		put ( stock::huffman_reverse ( static_cast < uint16_t > ( color >> shift & 255 ), 8 ), 8 );

}

void tests::webp_coins::put ( bool set, int32_t odds ) {

	uint32_t split = 1 + ( ( range - 1 ) * static_cast < uint32_t > ( odds ) >> 8 );

	if ( set ) {

		bottom += split;
		range -= split;

	} else {

		range = split;

	}

	while ( range < 128 ) {

		range <<= 1;

		if ( ( bottom & 0x80000000u ) != 0 )
			carry ( );

		bottom <<= 1;

		if ( --bits == 0 ) {

			bytes.push ( static_cast < uint8_t > ( bottom >> 24 ) );
			bottom &= 0xFFFFFFu;
			bits = 8;

		}

	}

}

void tests::webp_coins::number ( uint32_t value, int32_t count ) {

	for ( int32_t i = count - 1; i >= 0; i-- )
		put ( ( value >> i & 1 ) != 0, 128 );

}

void tests::webp_coins::carry ( ) {

	int32_t last = bytes.count ( ) - 1;

	while ( last >= 0 && bytes [ last ] == 255 )
		bytes [ last-- ] = 0;

	if ( last >= 0 )
		bytes [ last ]++;

}

void tests::webp_coins::finish ( ) {

	number ( 0, 32 );

}

void tests::webp_chunk_put ( stock::list < uint8_t >& into, const char* kind, const stock::list < uint8_t >& body ) {

	image::put_bytes ( into, kind, 4 );
	image::put_le32 ( into, static_cast < uint32_t > ( body.count ( ) ) );
	image::put_bytes ( into, body.data ( ), body.count ( ) );
	image::put_zeros ( into, body.count ( ) % 2 );

}

void tests::webp_file ( const stock::list < uint8_t >& chunks, stock::list < uint8_t >& into ) {

	into.clear ( );
	image::put_bytes ( into, "RIFF", 4 );
	image::put_le32 ( into, static_cast < uint32_t > ( chunks.count ( ) + 4 ) );
	image::put_bytes ( into, "WEBP", 4 );
	image::put_bytes ( into, chunks.data ( ), chunks.count ( ) );

}

void tests::webp_lossless_head ( webp_bits& into, int32_t width, int32_t height ) {

	into.put ( 0x2F, 8 );
	into.put ( static_cast < uint32_t > ( width - 1 ), 14 );
	into.put ( static_cast < uint32_t > ( height - 1 ), 14 );
	into.put ( 1, 1 );
	into.put ( 0, 3 );

}

void tests::webp_plain ( int32_t width, int32_t height, const uint32_t* colors, stock::list < uint8_t >& into ) {

	webp_bits bits;

	webp_lossless_head ( bits, width, height );
	bits.put ( 0, 3 );
	bits.every_channel ( );

	for ( int32_t i = 0; i < width * height; i++ )
		bits.pixel ( colors [ i ] );

	webp_chunk_put ( into, "VP8L", bits.bytes );

}

void tests::webp_lossy_head ( webp_coins& into, int32_t level, int32_t step ) {

	into.number ( 0, 2 );
	into.number ( 0, 1 );
	into.number ( 0, 1 );
	into.number ( static_cast < uint32_t > ( level ), 6 );
	into.number ( 0, 3 );
	into.number ( 0, 1 );
	into.number ( 0, 2 );
	into.number ( static_cast < uint32_t > ( step ), 7 );
	into.number ( 0, 5 );
	into.number ( 0, 1 );

	for ( int32_t i = 0; i < WEBP_PLANES * WEBP_BANDS * WEBP_NEIGHBORS * WEBP_TOKEN_ODDS; i++ )
		into.put ( false, ( &image::webp_token_update_odds [ 0 ] [ 0 ] [ 0 ] [ 0 ] ) [ i ] );

	into.number ( 1, 1 );
	into.number ( 128, 8 );

}

void tests::webp_lossy_body ( int32_t width, int32_t height, webp_coins& head, webp_coins& tokens, stock::list < uint8_t >& into ) {

	stock::list < uint8_t > body;

	head.finish ( );
	tokens.finish ( );
	webp_put_three ( body, head.bytes.count ( ) << 5 | 1 << 4 );
	webp_put_three ( body, 0x2A019D );
	image::put_le16 ( body, static_cast < uint32_t > ( width ) );
	image::put_le16 ( body, static_cast < uint32_t > ( height ) );
	image::put_bytes ( body, head.bytes.data ( ), head.bytes.count ( ) );
	image::put_bytes ( body, tokens.bytes.data ( ), tokens.bytes.count ( ) );
	webp_chunk_put ( into, "VP8 ", body );

}

void tests::webp_put_three ( stock::list < uint8_t >& into, int32_t value ) {

	image::put_le16 ( into, static_cast < uint32_t > ( value & 0xFFFF ) );
	image::put8 ( into, static_cast < uint32_t > ( value >> 16 ) );

}

void tests::webp_canvas ( int32_t width, int32_t height, int32_t flags, stock::list < uint8_t >& into ) {

	stock::list < uint8_t > body;

	image::put_le32 ( body, static_cast < uint32_t > ( flags ) );
	webp_put_three ( body, width - 1 );
	webp_put_three ( body, height - 1 );
	webp_chunk_put ( into, "VP8X", body );

}

void tests::webp_moment ( const int32_t place [ 4 ], int32_t time, int32_t flags, const uint32_t* colors, stock::list < uint8_t >& into ) {

	stock::list < uint8_t > body;

	webp_put_three ( body, place [ 0 ] / 2 );
	webp_put_three ( body, place [ 1 ] / 2 );
	webp_put_three ( body, place [ 2 ] - 1 );
	webp_put_three ( body, place [ 3 ] - 1 );
	webp_put_three ( body, time );
	image::put8 ( body, static_cast < uint32_t > ( flags ) );
	webp_plain ( place [ 2 ], place [ 3 ], colors, body );
	webp_chunk_put ( into, "ANMF", body );

}