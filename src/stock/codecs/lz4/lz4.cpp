#include "stock/codecs/lz4/lz4.h"
#include "stock/memory/bytes/bytes.h"

bool stock::lz4_length ( const uint8_t* bytes, int64_t size, int64_t& at, int64_t& length ) {

	uint8_t more = 255;

	if ( length != LZ4_LONG )
		return true;

	while ( more == 255 ) {

		if ( at >= size )
			return false;

		more = bytes [ at++ ];
		length += more;

	}

	return true;

}

bool stock::lz4_open ( const uint8_t* bytes, int64_t size, int64_t most, list < uint8_t >& out ) {

	int64_t at = 0;
	int64_t used = out.count ( );

	most += used;

	while ( at < size ) {

		uint8_t mark = bytes [ at++ ];
		int64_t plain = mark >> 4;
		int64_t repeat = mark & 15;

		if ( !lz4_length ( bytes, size, at, plain ) || plain > size - at || plain > most - used )
			return false;

		out.add ( bytes + at, static_cast < int32_t > ( plain ) );
		at += plain;
		used += plain;

		if ( at == size )
			return true;

		if ( size - at < 2 )
			return false;

		int64_t back = bytes [ at ] | bytes [ at + 1 ] << 8;

		at += 2;

		if ( !lz4_length ( bytes, size, at, repeat ) )
			return false;

		repeat += LZ4_MATCH_LEAST;

		if ( back == 0 || back > used || repeat > most - used )
			return false;

		out.resize ( static_cast < int32_t > ( used + repeat ) );

		uint8_t* to = out.data ( ) + used;

		for ( int64_t i = 0; i < repeat; i++ )
			to [ i ] = to [ i - back ];

		used += repeat;

	}

	return false;

}

void stock::lz4_length_put ( int64_t length, list < uint8_t >& out ) {

	if ( length < LZ4_LONG )
		return;

	for ( length -= LZ4_LONG; length >= 255; length -= 255 )
		out.push ( 255 );

	out.push ( static_cast < uint8_t > ( length ) );

}

void stock::lz4_piece_put ( const uint8_t* plain, int64_t amount, int64_t back, int64_t repeat, list < uint8_t >& out ) {

	int64_t kept = repeat > 0 ? repeat - LZ4_MATCH_LEAST : 0;

	out.push ( static_cast < uint8_t > ( ( amount < LZ4_LONG ? amount : LZ4_LONG ) << 4 | ( kept < LZ4_LONG ? kept : LZ4_LONG ) ) );
	lz4_length_put ( amount, out );
	out.add ( plain, static_cast < int32_t > ( amount ) );

	if ( repeat == 0 )
		return;

	out.push ( static_cast < uint8_t > ( back & 255 ) );
	out.push ( static_cast < uint8_t > ( back >> 8 ) );
	lz4_length_put ( kept, out );

}

void stock::lz4_pack ( const uint8_t* bytes, int64_t size, list < uint8_t >& out ) {

	list < int32_t > seen;
	int64_t plain = 0;
	int64_t at = 0;

	seen.fill ( 1 << LZ4_TABLE_BITS, -1 );

	while ( at + LZ4_LAST_MATCH < size ) {

		uint32_t four = 0;

		bytes_copy ( &four, bytes + at, 4 );

		int32_t& slot = seen [ static_cast < int32_t > ( four * 2654435761u >> ( 32 - LZ4_TABLE_BITS ) ) ];
		int64_t from = slot;
		int64_t length = 0;

		slot = static_cast < int32_t > ( at );

		if ( from >= 0 && at - from <= LZ4_BACK_MOST )
			while ( at + length < size - LZ4_LAST_PLAIN && bytes [ from + length ] == bytes [ at + length ] )
				length++;

		if ( length < LZ4_MATCH_LEAST ) {

			at++;

			continue;

		}

		lz4_piece_put ( bytes + plain, at - plain, at - from, length, out );
		at += length;
		plain = at;

	}

	lz4_piece_put ( bytes + plain, size - plain, 0, 0, out );

}