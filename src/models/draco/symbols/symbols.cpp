#include "models/draco/symbols/symbols.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/endian/endian.h"

int64_t models::draco_bytes::left ( ) const {

	return end - at;

}

uint8_t models::draco_bytes::byte ( ) {

	if ( at >= end ) {

		broken = true;

		return 0;

	}

	return data [ at++ ];

}

uint32_t models::draco_bytes::word ( ) {

	if ( left ( ) < 4 ) {

		broken = true;

		return 0;

	}

	at += 4;

	return stock::read_le32 ( data + at - 4 );

}

float models::draco_bytes::real ( ) {

	return stock::float_from_bits ( word ( ) );

}

uint64_t models::draco_bytes::number ( ) {

	uint64_t value = 0;

	for ( int32_t shift = 0; shift < 64; shift += 7 ) {

		uint8_t one = byte ( );

		value |= static_cast < uint64_t > ( one & 0x7F ) << shift;

		if ( ( one & 0x80 ) == 0 )
			return value;

	}

	broken = true;

	return 0;

}

int32_t models::draco_bytes::count ( int64_t most ) {

	uint64_t value = number ( );

	if ( value > static_cast < uint64_t > ( most ) )
		broken = true;

	return broken ? 0 : static_cast < int32_t > ( value );

}

models::draco_bytes models::draco_bytes::part ( uint64_t size ) {

	draco_bytes made;

	if ( broken || size > static_cast < uint64_t > ( left ( ) ) ) {

		broken = true;
		made.broken = true;

		return made;

	}

	made.data = data + at;
	made.end = static_cast < int64_t > ( size );
	at += made.end;

	return made;

}

uint32_t models::draco_bits::take ( int32_t bits ) {

	uint32_t value = 0;

	for ( int32_t got = 0; got < bits; ) {

		if ( room == 0 ) {

			held = from.byte ( );
			room = 8;

		}

		int32_t some = stock::min ( bits - got, room );

		value |= ( held & ( ( 1u << some ) - 1 ) ) << got;
		held >>= some;
		room -= some;
		got += some;

	}

	return value;

}

bool models::draco_state ( draco_bytes& from, uint32_t base, uint32_t& state ) {

	if ( from.broken || from.left ( ) < 1 )
		return false;

	int32_t used = ( from.data [ from.end - 1 ] >> 6 ) + 1;

	if ( from.left ( ) < used )
		return false;

	state = 0;

	for ( int32_t i = 0; i < used; i++ )
		state |= static_cast < uint32_t > ( from.data [ from.end - used + i ] ) << ( i * 8 );

	state = ( state & ( ( 1u << ( used * 8 - 2 ) ) - 1 ) ) + base;
	from.end -= used;

	return state < base * 256;

}

bool models::draco_flags_open ( draco_bytes& in, draco_flags& out ) {

	out.zero = in.byte ( );
	out.from = in.part ( in.number ( ) );

	return draco_state ( out.from, DRACO_FLAG_BASE, out.state );

}

bool models::draco_flags::take ( ) {

	uint32_t one = 256 - zero;

	if ( state < DRACO_FLAG_BASE && from.end > 0 )
		state = state * 256 + from.data [ --from.end ];

	uint32_t part = state / 256 * one;
	uint32_t rest = state % 256;
	bool set = rest < one;

	state = set ? part + rest : state - part - one;

	return set;

}

bool models::draco_coder_open ( draco_bytes& in, uint32_t precision, draco_coder& out ) {

	int32_t count = in.count ( stock::min ( in.left ( ) * 64, int64_t { 1 } << DRACO_PRECISION_MOST ) );
	uint64_t total = 0;

	out.precision = precision;

	while ( !in.broken && out.chances.count ( ) < count ) {

		uint32_t head = in.byte ( );
		uint32_t more = head & 3;
		uint32_t chance = more == 3 ? 0 : head >> 2;

		for ( uint32_t j = 0; more < 3 && j < more; j++ )
			chance |= static_cast < uint32_t > ( in.byte ( ) ) << ( 8 * ( j + 1 ) - 2 );

		for ( uint32_t j = 0; j <= ( more == 3 ? head >> 2 : 0 ); j++ ) {

			out.firsts.push ( static_cast < uint32_t > ( total ) );
			out.chances.push ( chance );
			total += chance;

		}

	}

	if ( in.broken || out.chances.count ( ) != count || total != precision )
		return false;

	out.symbol_at.reserve ( static_cast < int32_t > ( precision ) );

	for ( int32_t s = 0; s < count; s++ )
		for ( uint32_t j = 0; j < out.chances [ s ]; j++ )
			out.symbol_at.push ( s );

	out.from = in.part ( in.number ( ) );

	return draco_state ( out.from, precision * 4, out.state );

}

int32_t models::draco_coder::take ( ) {

	while ( state < precision * 4 && from.end > 0 )
		state = state * 256 + from.data [ --from.end ];

	uint32_t rest = state % precision;
	int32_t symbol = symbol_at [ static_cast < int32_t > ( rest ) ];

	state = state / precision * chances [ symbol ] + rest - firsts [ symbol ];

	return symbol;

}

bool models::draco_symbols ( draco_bytes& in, int32_t count, int32_t parts, stock::list < uint32_t >& out ) {

	draco_coder coder;
	int32_t way = in.byte ( );

	out.clear ( );

	if ( in.broken || parts < 1 || way > DRACO_RAW )
		return false;

	if ( way == DRACO_RAW ) {

		int32_t bits = in.byte ( );
		int32_t precision = stock::clamp ( bits * 3 / 2, DRACO_PRECISION_LEAST, DRACO_PRECISION_MOST );

		if ( bits < 1 || bits > DRACO_SYMBOL_BITS_MOST || !draco_coder_open ( in, 1u << precision, coder ) )
			return false;

		out.reserve ( count );

		for ( int32_t i = 0; i < count; i++ )
			out.push ( static_cast < uint32_t > ( coder.take ( ) ) );

		return true;

	}

	if ( !draco_coder_open ( in, DRACO_TAG_PRECISION, coder ) || coder.chances.count ( ) > DRACO_TAG_BITS_MOST + 1 )
		return false;

	draco_bits bits;

	bits.from = in;
	out.reserve ( count );

	for ( int32_t i = 0; i < count && !bits.from.broken; i += parts ) {

		int32_t width = coder.take ( );

		for ( int32_t k = 0; k < parts; k++ )
			out.push ( bits.take ( width ) );

	}

	in = bits.from;

	return !in.broken && out.count ( ) == count;

}

int32_t models::draco_signed ( uint32_t symbol ) {

	int32_t half = static_cast < int32_t > ( symbol >> 1 );

	return ( symbol & 1 ) != 0 ? -half - 1 : half;

}