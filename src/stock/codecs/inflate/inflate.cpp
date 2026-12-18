#include "stock/codecs/inflate/inflate.h"
#include "stock/codecs/adler/adler.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/codecs/crc/crc.h"

constinit const stock::inflate_bases stock::inflate_table = stock::inflate_bases_make ( );

void stock::inflate_code::make ( const uint8_t* lengths, int32_t symbols, int32_t bits ) {

	uint16_t codes [ INFLATE_LENGTH_SYMBOLS ];
	uint16_t starts [ HUFFMAN_LENGTH_MOST + 2 ] = { };

	mask = ( 1u << bits ) - 1;
	bytes_zero ( fast, sizeof ( fast ) );
	bytes_zero ( counts, sizeof ( counts ) );

	for ( int32_t i = 0; i < symbols; i++ )
		counts [ lengths [ i ] ]++;

	counts [ 0 ] = 0;

	for ( int32_t length = 1; length <= HUFFMAN_LENGTH_MOST; length++ )
		starts [ length + 1 ] = static_cast < uint16_t > ( starts [ length ] + counts [ length ] );

	huffman_codes ( lengths, symbols, codes );

	for ( int32_t i = 0; i < symbols; i++ ) {

		int32_t length = lengths [ i ];

		if ( length == 0 )
			continue;

		sorted [ starts [ length ]++ ] = static_cast < uint16_t > ( i );

		if ( length > bits )
			continue;

		for ( uint32_t at = huffman_reverse ( codes [ i ], length ); at <= mask; at += 1u << length )
			fast [ at ] = static_cast < uint16_t > ( ( i << 4 ) | length );

	}

}

int32_t stock::inflate_code::walk ( uint64_t held, int32_t count ) const {

	int32_t walked = 0;
	int32_t first = 0;
	int32_t index = 0;

	for ( int32_t length = 1; length <= HUFFMAN_LENGTH_MOST; length++ ) {

		if ( count < length )
			return INFLATE_WALK_CUT;

		walked |= static_cast < int32_t > ( ( held >> ( length - 1 ) ) & 1 );

		int32_t amount = counts [ length ];

		if ( walked >= first && walked - first < amount )
			return ( sorted [ index + walked - first ] << 4 ) | length;

		index += amount;
		first = ( first + amount ) << 1;
		walked <<= 1;

	}

	return INFLATE_WALK_NONE;

}

bool stock::inflate_code_allowed ( const uint8_t* lengths, int32_t symbols, bool may_be_empty ) {

	huffman_shape shape = huffman_shape_of ( lengths, symbols );
	int32_t used = 0;
	int32_t longest = 0;

	if ( shape == huffman_shape::COMPLETE )
		return true;

	if ( shape == huffman_shape::EMPTY )
		return may_be_empty;

	for ( int32_t i = 0; i < symbols; i++ ) {

		used += lengths [ i ] != 0 ? 1 : 0;
		longest = max ( longest, static_cast < int32_t > ( lengths [ i ] ) );

	}

	return shape == huffman_shape::SHORT && used == 1 && longest == 1;

}

stock::inflate_error stock::inflate_run::stored ( ) {

	uint32_t size = 0;
	uint32_t inverse = 0;
	int32_t drop = bits.count & 7;

	bits.held >>= drop;
	bits.count -= drop;

	if ( !bits.take ( 16, size ) || !bits.take ( 16, inverse ) )
		return inflate_error::TRUNCATED;

	if ( size != ( inverse ^ 0xFFFF ) )
		return inflate_error::STORED_LENGTH;

	if ( out->used + static_cast < int64_t > ( size ) > most )
		return inflate_error::TOO_LARGE;

	out->reserve ( out->used + static_cast < int32_t > ( size ) + INFLATE_SLACK );

	while ( size > 0 && bits.count >= 8 ) {

		out->items [ out->used++ ] = static_cast < uint8_t > ( bits.held );
		bits.held >>= 8;
		bits.count -= 8;
		size--;

	}

	if ( size == 0 )
		return inflate_error::NONE;

	bits.held = 0;
	bits.count = 0;

	if ( bits.end - bits.at < static_cast < int64_t > ( size ) )
		return inflate_error::TRUNCATED;

	bytes_copy ( out->items + out->used, bits.at, size );
	out->used += static_cast < int32_t > ( size );
	bits.at += size;

	return inflate_error::NONE;

}

stock::inflate_error stock::inflate_run::fixed ( ) {

	uint8_t sizes [ INFLATE_LENGTH_SYMBOLS ];

	for ( int32_t i = 0; i < INFLATE_LENGTH_SYMBOLS; i++ )
		sizes [ i ] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;

	lengths.make ( sizes, INFLATE_LENGTH_SYMBOLS, INFLATE_FAST_BITS );
	bytes_fill ( sizes, 5, INFLATE_DISTANCE_SYMBOLS );
	distances.make ( sizes, INFLATE_DISTANCE_SYMBOLS, INFLATE_FAST_BITS );

	return symbols ( );

}

stock::inflate_error stock::inflate_run::dynamic ( ) {

	const uint8_t order [ INFLATE_ORDER_SYMBOLS ] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
	uint8_t sizes [ INFLATE_LENGTH_SYMBOLS + INFLATE_DISTANCE_SYMBOLS ] = { };
	uint8_t order_sizes [ INFLATE_ORDER_SYMBOLS ] = { };
	uint32_t length_count = 0;
	uint32_t distance_count = 0;
	uint32_t order_count = 0;
	uint32_t at = 0;

	if ( !bits.take ( 5, length_count ) || !bits.take ( 5, distance_count ) || !bits.take ( 4, order_count ) )
		return inflate_error::TRUNCATED;

	length_count += 257;
	distance_count += 1;
	order_count += 4;

	if ( length_count > 286 || distance_count > 30 )
		return inflate_error::CODE_LENGTHS;

	for ( uint32_t i = 0; i < order_count; i++ ) {

		uint32_t value = 0;

		if ( !bits.take ( 3, value ) )
			return inflate_error::TRUNCATED;

		order_sizes [ order [ i ] ] = static_cast < uint8_t > ( value );

	}

	if ( huffman_shape_of ( order_sizes, INFLATE_ORDER_SYMBOLS ) != huffman_shape::COMPLETE )
		return inflate_error::CODE_LENGTHS;

	lengths.make ( order_sizes, INFLATE_ORDER_SYMBOLS, 7 );

	while ( at < length_count + distance_count ) {

		int32_t symbol = 0;
		uint32_t repeat = 0;
		uint8_t value = 0;

		bits.fill ( );

		inflate_error failed = inflate_symbol ( bits, lengths, symbol );

		if ( failed != inflate_error::NONE )
			return failed;

		if ( symbol < 16 ) {

			sizes [ at++ ] = static_cast < uint8_t > ( symbol );

			continue;

		}

		if ( symbol == 16 && at == 0 )
			return inflate_error::CODE_LENGTHS;

		if ( !bits.take ( symbol == 16 ? 2 : symbol == 17 ? 3 : 7, repeat ) )
			return inflate_error::TRUNCATED;

		repeat += symbol == 18 ? 11 : 3;
		value = symbol == 16 ? sizes [ at - 1 ] : 0;

		if ( at + repeat > length_count + distance_count )
			return inflate_error::CODE_LENGTHS;

		while ( repeat-- > 0 )
			sizes [ at++ ] = value;

	}

	if ( sizes [ 256 ] == 0 || !inflate_code_allowed ( sizes, static_cast < int32_t > ( length_count ), false ) || !inflate_code_allowed ( sizes + length_count, static_cast < int32_t > ( distance_count ), true ) )
		return inflate_error::CODE_LENGTHS;

	lengths.make ( sizes, static_cast < int32_t > ( length_count ), INFLATE_FAST_BITS );
	distances.make ( sizes + length_count, static_cast < int32_t > ( distance_count ), INFLATE_FAST_BITS );

	return symbols ( );

}

stock::inflate_error stock::inflate_run::symbols ( ) {

	inflate_error failed = inflate_error::NONE;
	inflate_bits stream = bits;
	uint8_t* items = out->items;
	int32_t used = out->used;
	int32_t room = out->room;
	int64_t limit = most;

	for ( ;; ) {

		int32_t symbol = 0;
		uint32_t extra = 0;

		if ( room - used < INFLATE_SLACK ) {

			out->used = used;
			out->reserve ( used + INFLATE_SLACK * 2 );
			items = out->items;
			room = out->room;

		}

		stream.fill ( );
		failed = inflate_symbol ( stream, lengths, symbol );

		if ( failed != inflate_error::NONE )
			break;

		if ( symbol < 256 ) {

			if ( used >= limit ) {

				failed = inflate_error::TOO_LARGE;

				break;

			}

			items [ used++ ] = static_cast < uint8_t > ( symbol );

			continue;

		}

		if ( symbol == 256 )
			break;

		if ( symbol > 285 ) {

			failed = inflate_error::SYMBOL;

			break;

		}

		if ( !stream.take ( inflate_table.length_extra [ symbol - 257 ], extra ) ) {

			failed = inflate_error::TRUNCATED;

			break;

		}

		int32_t length = inflate_table.length_base [ symbol - 257 ] + static_cast < int32_t > ( extra );

		failed = inflate_symbol ( stream, distances, symbol );

		if ( failed != inflate_error::NONE )
			break;

		if ( symbol > 29 ) {

			failed = inflate_error::SYMBOL;

			break;

		}

		if ( !stream.take ( inflate_table.distance_extra [ symbol ], extra ) ) {

			failed = inflate_error::TRUNCATED;

			break;

		}

		int32_t distance = inflate_table.distance_base [ symbol ] + static_cast < int32_t > ( extra );

		if ( distance > used - start || distance > window ) {

			failed = inflate_error::DISTANCE;

			break;

		}

		if ( used + static_cast < int64_t > ( length ) > limit ) {

			failed = inflate_error::TOO_LARGE;

			break;

		}

		uint8_t* to = items + used;
		const uint8_t* from = to - distance;

		if ( distance >= 8 ) {

			for ( int32_t i = 0; i < length; i += 8 )
				write_le64 ( to + i, read_le64 ( from + i ) );

		} else if ( distance == 1 ) {

			bytes_fill ( to, from [ 0 ], length );

		} else {

			for ( int32_t i = 0; i < length; i++ )
				to [ i ] = from [ i ];

		}

		used += length;

	}

	out->used = used;
	bits = stream;

	return failed;

}

stock::inflate_error stock::inflate_run::stream ( ) {

	for ( ;; ) {

		uint32_t last = 0;
		uint32_t kind = 0;

		if ( !bits.take ( 1, last ) || !bits.take ( 2, kind ) )
			return inflate_error::TRUNCATED;

		inflate_error failed = kind == 0 ? stored ( ) : kind == 1 ? fixed ( ) : kind == 2 ? dynamic ( ) : inflate_error::BLOCK_KIND;

		if ( failed != inflate_error::NONE )
			return failed;

		if ( last != 0 )
			return inflate_error::NONE;

	}

}

stock::inflate_error stock::inflate_stream ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most, int32_t window, int64_t& used ) {

	inflate_run run;

	run.bits.at = from;
	run.bits.end = from + size;
	run.out = &out;
	run.most = clamp ( most, static_cast < int64_t > ( 0 ), INFLATE_OUT_MOST );
	run.window = window;
	run.start = out.used;

	inflate_error failed = run.stream ( );

	used = run.bits.at - from - run.bits.count / 8;

	return failed;

}

stock::inflate_error stock::inflate ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most ) {

	int64_t used = 0;

	out.clear ( );

	inflate_error failed = inflate_stream ( from, size, out, most, INFLATE_WINDOW_MOST, used );

	if ( failed == inflate_error::NONE && used != size )
		failed = inflate_error::TRAILING;

	if ( failed != inflate_error::NONE )
		out.clear ( );

	return failed;

}

stock::inflate_error stock::inflate_zlib ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most ) {

	int64_t used = 0;

	out.clear ( );

	if ( size < 2 )
		return inflate_error::TRUNCATED;

	uint32_t method = from [ 0 ];
	uint32_t flags = from [ 1 ];

	if ( ( method & 15 ) != 8 || ( method >> 4 ) > 7 || ( method * 256 + flags ) % 31 != 0 )
		return inflate_error::HEADER;

	if ( ( flags & 0x20 ) != 0 )
		return inflate_error::DICTIONARY;

	inflate_error failed = inflate_stream ( from + 2, size - 2, out, most, 1 << ( ( method >> 4 ) + 8 ), used );
	int64_t left = size - 2 - used;

	if ( failed == inflate_error::NONE && left < 4 )
		failed = inflate_error::TRUNCATED;

	if ( failed == inflate_error::NONE && read_be32 ( from + 2 + used ) != adler32 ( out.data ( ), out.count ( ) ) )
		failed = inflate_error::CHECKSUM;

	if ( failed == inflate_error::NONE && left > 4 )
		failed = inflate_error::TRAILING;

	if ( failed != inflate_error::NONE )
		out.clear ( );

	return failed;

}

stock::inflate_error stock::inflate_gzip_member ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most, int64_t& used ) {

	int64_t skip = 10;
	int64_t taken = 0;
	int32_t before = out.count ( );

	if ( ( size >= 1 && from [ 0 ] != 0x1F ) || ( size >= 2 && from [ 1 ] != 0x8B ) )
		return inflate_error::HEADER;

	if ( size < 10 )
		return inflate_error::TRUNCATED;

	uint32_t flags = from [ 3 ];

	if ( from [ 2 ] != 8 || ( flags & 0xE0 ) != 0 )
		return inflate_error::HEADER;

	if ( ( flags & 4 ) != 0 ) {

		if ( size < skip + 2 )
			return inflate_error::TRUNCATED;

		skip += 2 + read_le16 ( from + skip );

		if ( size < skip )
			return inflate_error::TRUNCATED;

	}

	for ( uint32_t field = 8; field <= 16; field *= 2 ) {

		if ( ( flags & field ) == 0 )
			continue;

		while ( skip < size && from [ skip ] != 0 )
			skip++;

		if ( skip >= size )
			return inflate_error::TRUNCATED;

		skip++;

	}

	if ( ( flags & 2 ) != 0 ) {

		if ( size < skip + 2 )
			return inflate_error::TRUNCATED;

		if ( read_le16 ( from + skip ) != ( crc32 ( from, skip ) & 0xFFFF ) )
			return inflate_error::CHECKSUM;

		skip += 2;

	}

	inflate_error failed = inflate_stream ( from + skip, size - skip, out, most, INFLATE_WINDOW_MOST, taken );

	if ( failed != inflate_error::NONE )
		return failed;

	if ( size - skip - taken < 8 )
		return inflate_error::TRUNCATED;

	if ( read_le32 ( from + skip + taken ) != crc32 ( out.data ( ) + before, out.count ( ) - before ) )
		return inflate_error::CHECKSUM;

	if ( read_le32 ( from + skip + taken + 4 ) != static_cast < uint32_t > ( out.count ( ) - before ) )
		return inflate_error::LENGTH;

	used = skip + taken + 8;

	return inflate_error::NONE;

}

stock::inflate_error stock::inflate_gzip ( const uint8_t* from, int64_t size, list < uint8_t >& out, int64_t most ) {

	inflate_error failed = size > 0 ? inflate_error::NONE : inflate_error::TRUNCATED;

	out.clear ( );

	for ( int64_t at = 0; at < size && failed == inflate_error::NONE; ) {

		int64_t used = 0;

		failed = inflate_gzip_member ( from + at, size - at, out, most, used );
		at += used;

	}

	if ( failed != inflate_error::NONE )
		out.clear ( );

	return failed;

}

const char* stock::inflate_error_name ( inflate_error error ) {

	const char* names [ 13 ] = { "none", "truncated", "block kind", "stored length", "code lengths", "symbol", "distance", "too large", "trailing bytes", "header", "dictionary", "checksum", "length" };

	return names [ static_cast < int32_t > ( error ) ];

}