#include "sound/control/osc/osc.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

void sound::osc_words ( stock::list < uint8_t >& out, const char* words ) {

	int32_t size = stock::length ( words );

	out.add ( reinterpret_cast < const uint8_t* > ( words ), size );

	for ( int32_t i = 4 - size % 4; i > 0; i-- )
		out.push ( 0 );

}

int32_t sound::osc_words_end ( const uint8_t* bytes, int32_t size, int32_t at ) {

	int32_t end = at;

	while ( end < size && bytes [ end ] )
		end++;

	int32_t next = at + ( ( end - at ) / 4 + 1 ) * 4;

	return end < size && next <= size ? next : -1;

}

bool sound::osc_write ( const lathe::osc_message& one, stock::list < uint8_t >& out ) {

	char kinds [ LATHE_OSC_VALUES_MOST + 2 ] = { ',' };
	uint8_t word [ 8 ];

	if ( one.address [ 0 ] != '/' || one.count < 0 || one.count > LATHE_OSC_VALUES_MOST )
		return false;

	for ( int32_t i = 0; i < one.count; i++ ) {

		const lathe::osc_value& value = one.values [ i ];

		kinds [ i + 1 ] = value.kind == lathe::osc_kind::NUMBER ? 'f' : value.kind == lathe::osc_kind::WHOLE ? 'i' : value.kind == lathe::osc_kind::WORDS ? 's' : value.kind == lathe::osc_kind::SWITCH ? ( value.whole ? 'T' : 'F' ) : 'N';

	}

	osc_words ( out, one.address );
	osc_words ( out, kinds );

	for ( int32_t i = 0; i < one.count; i++ ) {

		const lathe::osc_value& value = one.values [ i ];

		if ( value.kind == lathe::osc_kind::WORDS )
			osc_words ( out, one.words + stock::clamp ( value.words, 0, LATHE_OSC_WORDS_MOST - 1 ) );

		if ( value.kind != lathe::osc_kind::NUMBER && value.kind != lathe::osc_kind::WHOLE )
			continue;

		stock::write_be32 ( word, value.kind == lathe::osc_kind::NUMBER ? stock::float_bits ( value.number ) : static_cast < uint32_t > ( value.whole ) );
		out.add ( word, 4 );

	}

	return true;

}

bool sound::osc_read ( const uint8_t* bytes, int32_t size, stock::list < lathe::osc_message >& out, int32_t depth ) {

	if ( size < OSC_BUNDLE_HEAD || stock::bytes_compare ( bytes, "#bundle", 8 ) != 0 ) {

		lathe::osc_message one;

		if ( !osc_read_one ( bytes, size, one ) )
			return false;

		out.push ( one );

		return true;

	}

	for ( int32_t at = OSC_BUNDLE_HEAD; at < size; ) {

		uint32_t part = size - at >= 4 ? stock::read_be32 ( bytes + at ) : 0xffffffffu;

		if ( depth >= OSC_DEPTH_MOST || part % 4 != 0 || part > static_cast < uint32_t > ( size - at - 4 ) || !osc_read ( bytes + at + 4, static_cast < int32_t > ( part ), out, depth + 1 ) )
			return false;

		at += 4 + static_cast < int32_t > ( part );

	}

	return true;

}

bool sound::osc_read_one ( const uint8_t* bytes, int32_t size, lathe::osc_message& out ) {

	int32_t kinds = osc_words_end ( bytes, size, 0 );
	int32_t used = 0;

	if ( kinds < 0 || bytes [ 0 ] != '/' || stock::length ( reinterpret_cast < const char* > ( bytes ) ) >= LATHE_OSC_ADDRESS_MOST )
		return false;

	stock::bytes_copy ( out.address, bytes, stock::length ( reinterpret_cast < const char* > ( bytes ) ) );

	if ( kinds == size )
		return true;

	int32_t at = bytes [ kinds ] == ',' ? osc_words_end ( bytes, size, kinds ) : -1;

	if ( at < 0 )
		return false;

	for ( int32_t k = kinds + 1; bytes [ k ]; k++ ) {

		char kind = static_cast < char > ( bytes [ k ] );
		bool words = kind == 's' || kind == 'S';
		int32_t wide = kind == 'h' || kind == 'd' || kind == 't' ? 8 : kind == 'i' || kind == 'f' || kind == 'c' || kind == 'r' || kind == 'm' || kind == 'b' ? 4 : 0;
		int32_t next = words ? osc_words_end ( bytes, size, at ) : at + wide;
		lathe::osc_value value;

		if ( kind == '[' || kind == ']' )
			continue;

		if ( next < 0 || next > size || ( !words && wide == 0 && kind != 'T' && kind != 'F' && kind != 'N' && kind != 'I' ) )
			return false;

		uint32_t first = wide >= 4 ? stock::read_be32 ( bytes + at ) : 0;

		if ( kind == 'b' ) {

			if ( first > static_cast < uint32_t > ( size - next ) )
				return false;

			next += static_cast < int32_t > ( ( first + 3 ) / 4 * 4 );

			if ( next > size )
				return false;

		}

		if ( kind == 'f' || kind == 'd' ) {

			value.kind = lathe::osc_kind::NUMBER;
			value.number = kind == 'f' ? stock::float_from_bits ( first ) : static_cast < float > ( stock::double_from_bits ( stock::read_be64 ( bytes + at ) ) );
			value.whole = stock::is_finite ( value.number ) ? static_cast < int32_t > ( stock::clamp ( value.number, -2147483520.0f, 2147483520.0f ) ) : 0;

		} else if ( words ) {

			int32_t length = stock::length ( reinterpret_cast < const char* > ( bytes + at ) );

			if ( used + length + 1 > LATHE_OSC_WORDS_MOST )
				return false;

			value.kind = lathe::osc_kind::WORDS;
			value.words = used;
			stock::bytes_copy ( out.words + used, bytes + at, length + 1 );
			used += length + 1;

		} else if ( kind == 'T' || kind == 'F' ) {

			value.kind = lathe::osc_kind::SWITCH;
			value.whole = kind == 'T' ? 1 : 0;
			value.number = static_cast < float > ( value.whole );

		} else if ( kind == 'i' || kind == 'c' || kind == 'h' ) {

			int64_t whole = kind == 'h' ? static_cast < int64_t > ( stock::read_be64 ( bytes + at ) ) : static_cast < int32_t > ( first );

			value.kind = lathe::osc_kind::WHOLE;
			value.whole = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( -2147483647 - 1 ), static_cast < int64_t > ( 2147483647 ) ) );
			value.number = static_cast < float > ( whole );

		}

		if ( out.count >= LATHE_OSC_VALUES_MOST )
			return false;

		out.values [ out.count++ ] = value;
		at = next;

	}

	return true;

}