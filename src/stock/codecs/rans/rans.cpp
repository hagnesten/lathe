#include "stock/codecs/rans/rans.h"
#include "stock/codecs/varint/varint.h"
#include "stock/essentials/endian/endian.h"
#include "stock/essentials/basics/basics.h"

void stock::rans_normalize ( const uint32_t* counts, int32_t symbols, uint16_t* freqs ) {

	uint64_t total = 0;
	uint64_t left [ RANS_SYMBOLS_MOST ] = { };
	int32_t sum = 0;

	for ( int32_t i = 0; i < symbols; i++ )
		total += counts [ i ];

	for ( int32_t i = 0; i < symbols; i++ ) {

		uint64_t scaled = static_cast < uint64_t > ( counts [ i ] ) * RANS_SCALE;

		freqs [ i ] = static_cast < uint16_t > ( counts [ i ] == 0 ? 0 : max ( scaled / total, static_cast < uint64_t > ( 1 ) ) );
		left [ i ] = counts [ i ] == 0 || scaled / total == 0 ? 0 : scaled % total;
		sum += freqs [ i ];

	}

	while ( sum < RANS_SCALE ) {

		int32_t best = -1;

		for ( int32_t i = 0; i < symbols; i++ )
			if ( counts [ i ] != 0 && ( best < 0 || left [ i ] > left [ best ] ) )
				best = i;

		freqs [ best ]++;
		left [ best ] = 0;
		sum++;

	}

	while ( sum > RANS_SCALE ) {

		int32_t best = -1;

		for ( int32_t i = 0; i < symbols; i++ )
			if ( freqs [ i ] > 1 && ( best < 0 || freqs [ i ] > freqs [ best ] ) )
				best = i;

		freqs [ best ]--;
		sum--;

	}

}

void stock::rans_encode ( const uint8_t* symbols, int32_t count, list < uint8_t >& out ) {

	uint32_t counts [ RANS_SYMBOLS_MOST ] = { };
	uint16_t freqs [ RANS_SYMBOLS_MOST ] = { };
	uint16_t starts [ RANS_SYMBOLS_MOST ] = { };
	uint32_t states [ 2 ] = { RANS_LOW, RANS_LOW };
	int32_t used = 0;

	if ( count == 0 ) {

		out.push ( 0 );

		return;

	}

	for ( int32_t i = 0; i < count; i++ )
		counts [ symbols [ i ] ]++;

	for ( int32_t i = 0; i < RANS_SYMBOLS_MOST; i++ )
		if ( counts [ i ] != 0 )
			used = i + 1;

	rans_normalize ( counts, used, freqs );
	varint_put ( out, static_cast < uint32_t > ( used ) );

	for ( int32_t i = 0; i < used; i++ ) {

		varint_put ( out, freqs [ i ] );

		if ( i + 1 < used )
			starts [ i + 1 ] = static_cast < uint16_t > ( starts [ i ] + freqs [ i ] );

	}

	list < uint8_t > buffer;

	buffer.resize ( count * 2 + 16 );

	uint8_t* end = buffer.data ( ) + buffer.count ( );
	uint8_t* at = end;

	for ( int32_t i = count - 1; i >= 0; i-- ) {

		uint32_t& state = states [ i & 1 ];
		uint32_t freq = freqs [ symbols [ i ] ];
		uint32_t top = ( ( RANS_LOW >> RANS_SCALE_BITS ) << 8 ) * freq;

		while ( state >= top ) {

			*--at = static_cast < uint8_t > ( state );
			state >>= 8;

		}

		state = ( ( state / freq ) << RANS_SCALE_BITS ) + state % freq + starts [ symbols [ i ] ];

	}

	at -= 4;
	write_le32 ( at, states [ 1 ] );
	at -= 4;
	write_le32 ( at, states [ 0 ] );
	varint_put ( out, static_cast < uint32_t > ( end - at ) );
	out.add ( at, static_cast < int32_t > ( end - at ) );

}

bool stock::rans_decode ( const uint8_t*& at, const uint8_t* end, uint8_t* symbols, int32_t count, rans_slot* slots ) {

	uint32_t used = 0;
	uint32_t total = 0;
	uint32_t length = 0;

	if ( !varint_take ( at, end, used ) )
		return false;

	if ( used == 0 )
		return count == 0;

	if ( used > RANS_SYMBOLS_MOST || count <= 0 )
		return false;

	for ( uint32_t symbol = 0; symbol < used; symbol++ ) {

		uint32_t freq = 0;

		if ( !varint_take ( at, end, freq ) || freq > RANS_SCALE - total )
			return false;

		for ( uint32_t k = 0; k < freq; k++ )
			slots [ total + k ] = { static_cast < uint16_t > ( freq ), static_cast < uint16_t > ( k ), static_cast < uint8_t > ( symbol ) };

		total += freq;

	}

	if ( total != RANS_SCALE || !varint_take ( at, end, length ) || length < 8 || length > static_cast < uint64_t > ( end - at ) )
		return false;

	const uint8_t* read = at;
	const uint8_t* stop = at + length;
	uint32_t first = read_le32 ( read );
	uint32_t second = read_le32 ( read + 4 );
	int32_t i = 0;

	at = stop;
	read += 8;

	if ( first < RANS_LOW || first >= RANS_LOW << 8 || second < RANS_LOW || second >= RANS_LOW << 8 )
		return false;

	for ( ; i + 1 < count && stop - read >= 4; i += 2 ) {

		const rans_slot& one = slots [ first & ( RANS_SCALE - 1 ) ];

		symbols [ i ] = one.symbol;
		first = one.freq * ( first >> RANS_SCALE_BITS ) + one.within;

		if ( first < RANS_LOW )
			first = ( first << 8 ) | *read++;

		if ( first < RANS_LOW )
			first = ( first << 8 ) | *read++;

		const rans_slot& two = slots [ second & ( RANS_SCALE - 1 ) ];

		symbols [ i + 1 ] = two.symbol;
		second = two.freq * ( second >> RANS_SCALE_BITS ) + two.within;

		if ( second < RANS_LOW )
			second = ( second << 8 ) | *read++;

		if ( second < RANS_LOW )
			second = ( second << 8 ) | *read++;

	}

	for ( ; i < count; i++ ) {

		uint32_t& state = ( i & 1 ) == 0 ? first : second;
		const rans_slot& slot = slots [ state & ( RANS_SCALE - 1 ) ];

		symbols [ i ] = slot.symbol;
		state = slot.freq * ( state >> RANS_SCALE_BITS ) + slot.within;

		while ( state < RANS_LOW ) {

			if ( read >= stop )
				return false;

			state = ( state << 8 ) | *read++;

		}

	}

	return first == RANS_LOW && second == RANS_LOW && read == stop;

}