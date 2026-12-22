#include "stock/codecs/zstd/entropy/entropy.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool stock::zstd_bits::open ( const uint8_t* from, int64_t given ) {

	bytes = from;
	size = given;

	if ( size <= 0 || from [ size - 1 ] == 0 )
		return false;

	left = size * 8 - __builtin_clz ( from [ size - 1 ] ) + 23;

	return true;

}

uint64_t stock::zstd_bits::peek ( int32_t count ) const {

	int64_t from = left - count;
	int64_t first = max ( from, 0ll ) >> 3;
	int64_t last = ( left + 7 ) >> 3;
	uint64_t held = 0;

	if ( first + 8 <= size )
		held = read_le64 ( bytes + first );
	else
		for ( int64_t i = first; i < last; i++ )
			held |= static_cast < uint64_t > ( bytes [ i ] ) << ( ( i - first ) * 8 );

	held = from >= 0 ? held >> ( from & 7 ) : held << -from;

	return held & ( ( 1ull << count ) - 1 );

}

uint64_t stock::zstd_bits::take ( int32_t count ) {

	uint64_t value = left > 0 ? peek ( count ) : 0;

	left -= count;

	return value;

}

void stock::zstd_states::make ( const int16_t* shares, int32_t symbols, int32_t accuracy ) {

	int32_t size = 1 << accuracy;
	int32_t top = size;
	uint16_t next [ ZSTD_SYMBOLS_MOST ] = { };

	bits = accuracy;

	for ( int32_t s = 0; s < symbols; s++ ) {

		next [ s ] = static_cast < uint16_t > ( shares [ s ] < 0 ? 1 : shares [ s ] );

		if ( shares [ s ] < 0 )
			states [ --top ].symbol = static_cast < uint8_t > ( s );

	}

	int32_t at = 0;

	for ( int32_t s = 0; s < symbols; s++ )
		for ( int32_t i = 0; i < shares [ s ]; i++ ) {

			states [ at ].symbol = static_cast < uint8_t > ( s );

			do
				at = ( at + ( size >> 1 ) + ( size >> 3 ) + 3 ) & ( size - 1 );
			while ( at >= top );

		}

	for ( int32_t i = 0; i < size; i++ ) {

		uint32_t turn = next [ states [ i ].symbol ]++;

		states [ i ].bits = static_cast < uint8_t > ( accuracy - 31 + __builtin_clz ( turn ) );
		states [ i ].base = static_cast < uint16_t > ( ( turn << states [ i ].bits ) - static_cast < uint32_t > ( size ) );

	}

}

bool stock::zstd_states::read ( const uint8_t*& at, const uint8_t* end, int32_t symbols, int32_t accuracy_most ) {

	int16_t shares [ ZSTD_SYMBOLS_MOST ] = { };
	int64_t limit = ( end - at ) * 8;
	int64_t used = 4;

	if ( at >= end )
		return false;

	int32_t accuracy = ( *at & 15 ) + 5;
	int32_t left = 1 << accuracy;
	int32_t symbol = 0;

	if ( accuracy > accuracy_most )
		return false;

	auto look = [ & ] ( int32_t count ) {

		uint32_t value = 0;

		for ( int64_t i = 0; i < count; i++ )
			if ( used + i < limit )
				value |= static_cast < uint32_t > ( ( at [ ( used + i ) >> 3 ] >> ( ( used + i ) & 7 ) ) & 1 ) << i;

		return static_cast < int32_t > ( value );

	};

	while ( left > 0 && used < limit ) {

		if ( symbol >= symbols )
			return false;

		int32_t wide = 32 - __builtin_clz ( static_cast < uint32_t > ( left + 1 ) );
		int32_t spare = ( 1 << wide ) - 2 - left;
		int32_t value = look ( wide );
		int32_t low = value & ( ( 1 << ( wide - 1 ) ) - 1 );

		if ( low < spare ) {

			value = low;
			used += wide - 1;

		} else {

			value -= value >= 1 << ( wide - 1 ) ? spare : 0;
			used += wide;

		}

		shares [ symbol++ ] = static_cast < int16_t > ( value - 1 );
		left -= value == 0 ? 1 : value - 1;

		for ( int32_t again = 3; value == 1 && again == 3; used += 2 ) {

			again = look ( 2 );
			symbol += again;

		}

	}

	if ( left != 0 || used > limit || symbol > symbols )
		return false;

	at += ( used + 7 ) >> 3;
	make ( shares, symbols, accuracy );

	return true;

}

int32_t stock::zstd_weights ( const uint8_t* from, int64_t size, uint8_t* weights ) {

	const uint8_t* at = from;
	zstd_states table;
	zstd_bits source;

	if ( !table.read ( at, from + size, 13, ZSTD_WEIGHT_BITS_MOST ) || !source.open ( at, from + size - at ) )
		return 0;

	zstd_state now [ 2 ];
	int32_t count = 0;

	for ( zstd_state& one : now )
		one = table.states [ source.take ( table.bits ) ];

	if ( source.left < 0 )
		return 0;

	for ( ; count < 254; count++ ) {

		zstd_state& one = now [ count & 1 ];

		weights [ count ] = one.symbol;

		if ( source.left < one.bits ) {

			weights [ count + 1 ] = now [ ( count + 1 ) & 1 ].symbol;

			return count + 2;

		}

		one = table.states [ one.base + source.take ( one.bits ) ];

	}

	return 0;

}

bool stock::zstd_letters::make ( uint8_t* weights, int32_t count ) {

	uint32_t total = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( weights [ i ] > ZSTD_LETTER_BITS_MOST )
			return false;

		total += weights [ i ] ? 1u << ( weights [ i ] - 1 ) : 0;

	}

	if ( total == 0 || total >= 1u << ZSTD_LETTER_BITS_MOST )
		return false;

	bits = 32 - __builtin_clz ( total );

	uint32_t rest = ( 1u << bits ) - total;

	if ( rest & ( rest - 1 ) )
		return false;

	weights [ count ] = static_cast < uint8_t > ( 32 - __builtin_clz ( rest ) );

	int32_t at = 0;

	for ( int32_t weight = 1; weight <= bits; weight++ )
		for ( int32_t letter = 0; letter <= count; letter++ )
			for ( int32_t i = 0; weights [ letter ] == weight && i < 1 << ( weight - 1 ); i++ ) {

				letters [ at ].letter = static_cast < uint8_t > ( letter );
				letters [ at++ ].bits = static_cast < uint8_t > ( bits + 1 - weight );

			}

	return true;

}

bool stock::zstd_letters::read ( const uint8_t*& at, const uint8_t* end ) {

	uint8_t weights [ 256 ] = { };

	bits = 0;

	if ( at >= end )
		return false;

	int32_t size = *at++;
	int32_t count = size - 127;

	if ( size < 128 ) {

		if ( end - at < size )
			return false;

		count = zstd_weights ( at, size, weights );
		at += size;

		return count > 0 && make ( weights, count );

	}

	if ( end - at < ( count + 1 ) / 2 )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		weights [ i ] = i & 1 ? at [ i >> 1 ] & 15 : at [ i >> 1 ] >> 4;

	at += ( count + 1 ) / 2;

	return make ( weights, count );

}

bool stock::zstd_letters::unpack ( const uint8_t* from, int64_t size, uint8_t* out, int64_t count ) const {

	zstd_bits source;

	if ( !source.open ( from, size ) )
		return false;

	for ( int64_t i = 0; i < count; i++ ) {

		if ( source.left <= 0 )
			return false;

		const zstd_letter& one = letters [ source.peek ( bits ) ];

		out [ i ] = one.letter;
		source.left -= one.bits;

	}

	return source.left == 0;

}