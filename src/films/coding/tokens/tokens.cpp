#include "films/coding/tokens/tokens.h"
#include "stock/codecs/varint/varint.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

int32_t films::token_size ( int32_t value ) {

	int32_t left = value < 0 ? -value : value;
	int32_t size = 0;

	while ( left > 0 ) {

		left >>= 1;
		size++;

	}

	return size;

}

int32_t films::token_near ( int32_t at ) {

	return at < 3 ? 1 : at < 10 ? 2 : 3;

}

void films::token_put ( token_list& to, int32_t table, int32_t symbol, int32_t value, int32_t bits ) {

	to.tokens.push ( token { static_cast < uint8_t > ( table ), static_cast < uint8_t > ( symbol ) } );

	if ( bits == 0 )
		return;

	to.held |= static_cast < uint64_t > ( value < 0 ? value + ( 1 << bits ) - 1 : value ) << to.count;
	to.count += bits;

	while ( to.count >= 8 ) {

		to.bits.push ( static_cast < uint8_t > ( to.held ) );
		to.held >>= 8;
		to.count -= 8;

	}

}

void films::token_flush ( token_list& to ) {

	if ( to.count > 0 )
		to.bits.push ( static_cast < uint8_t > ( to.held ) );

	to.held = 0;
	to.count = 0;

}

void films::token_count ( const token_list& from, token_counts& into ) {

	for ( const token& one : from.tokens )
		into.of [ one.table ] [ one.symbol ]++;

}

void films::token_share ( const token_counts& from, token_shares& out ) {

	out = token_shares ( );

	for ( int32_t t = 0; t < TOKENS_TABLES; t++ ) {

		uint64_t total = 0;

		for ( uint32_t one : from.of [ t ] )
			total += one;

		if ( total > 0 )
			stock::rans_normalize ( from.of [ t ], RANS_SYMBOLS_MOST, out.freqs [ t ] );

	}

}

void films::token_shares_write ( const token_shares& from, stock::list < uint8_t >& out ) {

	for ( const uint16_t ( &freqs ) [ RANS_SYMBOLS_MOST ] : from.freqs ) {

		int32_t used = 0;

		for ( uint16_t one : freqs )
			used += one > 0 ? 1 : 0;

		stock::varint_put ( out, static_cast < uint32_t > ( used ) );

		for ( int32_t i = 0, last = -1; i < RANS_SYMBOLS_MOST; i++ ) {

			if ( freqs [ i ] == 0 )
				continue;

			stock::varint_put ( out, static_cast < uint32_t > ( i - last - 1 ) );
			stock::varint_put ( out, freqs [ i ] );
			last = i;

		}

	}

}

bool films::token_shares_read ( const uint8_t*& at, const uint8_t* end, token_tables& out ) {

	for ( int32_t t = 0; t < TOKENS_TABLES; t++ ) {

		uint32_t used = 0;
		uint32_t symbol = 0;
		uint32_t total = 0;

		if ( !stock::varint_take ( at, end, used ) || used > RANS_SYMBOLS_MOST )
			return false;

		out.there [ t ] = used > 0;

		for ( uint32_t i = 0; i < used; i++ ) {

			uint32_t gap = 0;
			uint32_t freq = 0;

			if ( !stock::varint_take ( at, end, gap ) || gap >= RANS_SYMBOLS_MOST || !stock::varint_take ( at, end, freq ) || freq == 0 || freq > RANS_SCALE - total )
				return false;

			symbol += gap;

			if ( symbol >= RANS_SYMBOLS_MOST )
				return false;

			for ( uint32_t k = 0; k < freq; k++ )
				out.slots [ t ] [ total + k ] = { static_cast < uint16_t > ( freq ), static_cast < uint16_t > ( k ), static_cast < uint8_t > ( symbol ) };

			total += freq;
			symbol++;

		}

		if ( used > 0 && total != RANS_SCALE )
			return false;

	}

	return true;

}

void films::token_pack ( const token_list& from, const token_shares& by, stock::list < uint8_t >& out ) {

	uint16_t starts [ TOKENS_TABLES ] [ RANS_SYMBOLS_MOST ] = { };
	uint32_t states [ 2 ] = { RANS_LOW, RANS_LOW };
	stock::list < uint8_t > buffer;

	for ( int32_t t = 0; t < TOKENS_TABLES; t++ )
		for ( int32_t i = 0; i + 1 < RANS_SYMBOLS_MOST; i++ )
			starts [ t ] [ i + 1 ] = static_cast < uint16_t > ( starts [ t ] [ i ] + by.freqs [ t ] [ i ] );

	buffer.resize ( from.tokens.count ( ) * 2 + 16 );

	uint8_t* end = buffer.data ( ) + buffer.count ( );
	uint8_t* at = end;

	for ( int32_t i = from.tokens.count ( ) - 1; i >= 0; i-- ) {

		const token& one = from.tokens [ i ];
		uint32_t& state = states [ i & 1 ];
		uint32_t freq = by.freqs [ one.table ] [ one.symbol ];
		uint32_t top = ( ( RANS_LOW >> RANS_SCALE_BITS ) << 8 ) * freq;

		while ( state >= top ) {

			*--at = static_cast < uint8_t > ( state );
			state >>= 8;

		}

		state = ( ( state / freq ) << RANS_SCALE_BITS ) + state % freq + starts [ one.table ] [ one.symbol ];

	}

	at -= 4;
	stock::write_le32 ( at, states [ 1 ] );
	at -= 4;
	stock::write_le32 ( at, states [ 0 ] );
	stock::varint_put ( out, static_cast < uint32_t > ( end - at ) );
	out.add ( at, static_cast < int32_t > ( end - at ) );
	out.add ( from.bits.data ( ), from.bits.count ( ) );

}

bool films::token_open ( token_reader& from, const token_tables& tables, const uint8_t* bytes, int64_t size ) {

	const uint8_t* at = bytes;
	const uint8_t* end = bytes + size;
	uint32_t length = 0;

	if ( !stock::varint_take ( at, end, length ) || length < 8 || length > static_cast < uint64_t > ( end - at ) )
		return false;

	from = token_reader ( );
	from.tables = &tables;
	from.states [ 0 ] = stock::read_le32 ( at );
	from.states [ 1 ] = stock::read_le32 ( at + 4 );
	from.at = at + 8;
	from.stop = at + length;
	from.bits_at = from.stop;
	from.bits_stop = end;

	return from.states [ 0 ] >= RANS_LOW && from.states [ 0 ] < RANS_LOW << 8 && from.states [ 1 ] >= RANS_LOW && from.states [ 1 ] < RANS_LOW << 8;

}

bool films::token_closed ( const token_reader& from ) {

	return !from.bad && from.at == from.stop && from.states [ 0 ] == RANS_LOW && from.states [ 1 ] == RANS_LOW && from.bits_at == from.bits_stop;

}

void films::token_refill ( token_reader& from, int32_t bits ) {

	while ( from.count <= 56 && from.bits_at < from.bits_stop ) {

		from.held |= static_cast < uint64_t > ( *from.bits_at++ ) << from.count;
		from.count += 8;

	}

	if ( from.count >= bits )
		return;

	from.bad = true;
	from.held = 0;
	from.count = bits;

}