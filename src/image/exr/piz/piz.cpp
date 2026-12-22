#include "image/exr/piz/piz.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool image::piz_unpack ( const exr_part& part, const exr_box& box, const uint8_t* from, int32_t size, stock::list < uint8_t >& planes ) {

	if ( size < 4 )
		return false;

	uint8_t used [ PIZ_BITMAP ] = { };
	int32_t lowest = stock::read_le16 ( from );
	int32_t highest = stock::read_le16 ( from + 2 );
	int32_t at = 4;

	if ( highest >= PIZ_BITMAP )
		return false;

	if ( lowest <= highest ) {

		int32_t count = highest - lowest + 1;

		if ( count > size - at )
			return false;

		stock::bytes_copy ( used + lowest, from + at, count );
		at += count;

	}

	stock::list < uint16_t > table;
	stock::list < uint16_t > values;

	for ( int32_t i = 0; i < 65536; i++ )
		if ( i == 0 || ( used [ i >> 3 ] >> ( i & 7 ) & 1 ) != 0 )
			table.push ( static_cast < uint16_t > ( i ) );

	int32_t most = table.count ( ) - 1;

	table.resize ( 65536 );
	values.resize ( planes.count ( ) / 2 );

	if ( size - at < 4 || stock::read_le32 ( from + at ) > static_cast < uint32_t > ( size - at - 4 ) || !piz_symbols ( from + at + 4, static_cast < int32_t > ( stock::read_le32 ( from + at ) ), values ) )
		return false;

	uint16_t* channel = values.data ( );

	for ( const exr_channel& one : part.channels ) {

		int32_t wide = exr_samples ( box.x, box.width, one.x_step );
		int32_t high = exr_samples ( box.y, box.height, one.y_step );
		int32_t words = exr_sample_bytes ( one.kind ) / 2;

		for ( int32_t i = 0; i < words && wide > 0 && high > 0; i++ )
			piz_waves ( channel + i, wide, words, high, wide * words, most );

		channel += wide * high * words;

	}

	for ( int32_t i = 0; i < values.count ( ); i++ )
		store16 ( planes.data ( ) + i * 2, table [ values [ i ] ] );

	return true;

}

bool image::piz_bits::need ( int32_t amount ) {

	while ( count < amount && at < end ) {

		held = ( held << 8 ) | *at++;
		count += 8;

	}

	return count >= amount;

}

uint32_t image::piz_bits::take ( int32_t amount ) {

	count -= amount;

	return static_cast < uint32_t > ( held >> count ) & ( ( 1u << amount ) - 1u );

}

bool image::piz_symbols ( const uint8_t* from, int32_t size, stock::list < uint16_t >& out ) {

	if ( size == 0 )
		return out.empty ( );

	if ( size < PIZ_HEAD )
		return false;

	uint32_t first = stock::read_le32 ( from );
	uint32_t last = stock::read_le32 ( from + 4 );
	piz_code code;
	piz_bits bits;

	if ( first >= PIZ_SYMBOLS || last >= PIZ_SYMBOLS || first > last )
		return false;

	bits.at = from + PIZ_HEAD;
	bits.end = from + size;

	if ( !piz_code_read ( bits, static_cast < int32_t > ( first ), static_cast < int32_t > ( last ), code ) || !piz_code_make ( code ) )
		return false;

	int32_t repeat = static_cast < int32_t > ( last );
	int32_t made = 0;

	bits.at -= bits.count / 8;
	bits.count = 0;

	while ( made < out.count ( ) ) {

		int32_t symbol = 0;

		if ( !piz_symbol ( bits, code, symbol ) )
			return false;

		if ( symbol != repeat ) {

			out [ made++ ] = static_cast < uint16_t > ( symbol );

			continue;

		}

		if ( made == 0 || !bits.need ( 8 ) )
			return false;

		int32_t count = static_cast < int32_t > ( bits.take ( 8 ) );

		if ( count > out.count ( ) - made )
			return false;

		for ( int32_t i = 0; i < count; i++ )
			out [ made + i ] = out [ made - 1 ];

		made += count;

	}

	return true;

}

bool image::piz_code_read ( piz_bits& bits, int32_t first, int32_t last, piz_code& code ) {

	code.lengths.fill ( PIZ_SYMBOLS, 0 );

	for ( int32_t i = first; i <= last; i++ ) {

		if ( !bits.need ( 6 ) )
			return false;

		int32_t length = static_cast < int32_t > ( bits.take ( 6 ) );

		if ( length < PIZ_SHORT_RUN ) {

			code.lengths [ i ] = static_cast < uint8_t > ( length );

			continue;

		}

		if ( length == PIZ_LONG_RUN && !bits.need ( 8 ) )
			return false;

		int32_t zeros = length == PIZ_LONG_RUN ? static_cast < int32_t > ( bits.take ( 8 ) ) + PIZ_LONG_RUN - PIZ_SHORT_RUN + 2 : length - PIZ_SHORT_RUN + 2;

		if ( zeros > last - i + 1 )
			return false;

		i += zeros - 1;

	}

	return true;

}

bool image::piz_code_make ( piz_code& code ) {

	uint64_t next = 0;

	for ( uint8_t length : code.lengths )
		if ( length > 0 )
			code.counts [ length ]++;

	for ( int32_t length = PIZ_LENGTH_MOST; length > 0; length-- ) {

		code.firsts [ length ] = next;
		next += static_cast < uint64_t > ( code.counts [ length ] );

		if ( next > 1ull << length )
			return false;

		if ( code.counts [ length ] > 0 && code.longest == 0 )
			code.longest = length;

		next >>= 1;

	}

	int32_t total = 0;

	for ( int32_t length = 1; length <= PIZ_LENGTH_MOST; length++ ) {

		code.starts [ length ] = total;
		total += code.counts [ length ];

	}

	int32_t filled [ PIZ_LENGTH_MOST + 1 ] = { };

	code.sorted.resize ( total );
	code.fast.fill ( 1 << PIZ_FAST_BITS, 0 );

	for ( int32_t symbol = 0; symbol < PIZ_SYMBOLS; symbol++ ) {

		int32_t length = code.lengths [ symbol ];

		if ( length == 0 )
			continue;

		int32_t rank = filled [ length ]++;

		code.sorted [ code.starts [ length ] + rank ] = symbol;

		if ( length > PIZ_FAST_BITS )
			continue;

		int32_t room = 1 << ( PIZ_FAST_BITS - length );
		int32_t slot = static_cast < int32_t > ( code.firsts [ length ] + static_cast < uint64_t > ( rank ) ) * room;

		for ( int32_t i = 0; i < room; i++ )
			code.fast [ slot + i ] = static_cast < uint32_t > ( symbol ) << 6 | static_cast < uint32_t > ( length );

	}

	return total > 0 && code.counts [ PIZ_LENGTH_MOST ] == 0;

}

bool image::piz_symbol ( piz_bits& bits, const piz_code& code, int32_t& symbol ) {

	bool ready = bits.need ( PIZ_FAST_BITS );
	uint64_t shown = ready ? bits.held >> ( bits.count - PIZ_FAST_BITS ) : bits.held << ( PIZ_FAST_BITS - bits.count );
	uint32_t entry = code.fast [ static_cast < int32_t > ( shown & ( ( 1u << PIZ_FAST_BITS ) - 1u ) ) ];
	int32_t length = static_cast < int32_t > ( entry & 63 );

	if ( length > 0 && length <= bits.count ) {

		bits.count -= length;
		symbol = static_cast < int32_t > ( entry >> 6 );

		return true;

	}

	for ( length = 1; length <= code.longest && bits.need ( length ); length++ ) {

		uint64_t value = bits.held >> ( bits.count - length ) & ( ( 1ull << length ) - 1 );
		uint64_t rank = value - code.firsts [ length ];

		if ( value < code.firsts [ length ] || rank >= static_cast < uint64_t > ( code.counts [ length ] ) )
			continue;

		bits.count -= length;
		symbol = code.sorted [ code.starts [ length ] + static_cast < int32_t > ( rank ) ];

		return true;

	}

	return false;

}

void image::piz_waves ( uint16_t* values, int32_t wide, int32_t across, int32_t high, int32_t down, int32_t most ) {

	bool small = most < 1 << 14;
	int32_t reach = 1;

	while ( reach * 2 <= stock::min ( wide, high ) )
		reach *= 2;

	for ( int32_t step = reach / 2; step >= 1; step /= 2 ) {

		int32_t y = 0;

		for ( ; y + step * 2 <= high; y += step * 2 ) {

			uint16_t* upper = values + static_cast < int64_t > ( y ) * down;
			uint16_t* lower = upper + static_cast < int64_t > ( step ) * down;
			int32_t x = 0;

			for ( ; x + step * 2 <= wide; x += step * 2 ) {

				int32_t left = x * across;
				int32_t right = left + step * across;

				piz_pair ( upper [ left ], lower [ left ], small );
				piz_pair ( upper [ right ], lower [ right ], small );
				piz_pair ( upper [ left ], upper [ right ], small );
				piz_pair ( lower [ left ], lower [ right ], small );

			}

			if ( ( wide & step ) != 0 )
				piz_pair ( upper [ x * across ], lower [ x * across ], small );

		}

		if ( ( high & step ) == 0 )
			continue;

		uint16_t* row = values + static_cast < int64_t > ( y ) * down;

		for ( int32_t x = 0; x + step * 2 <= wide; x += step * 2 )
			piz_pair ( row [ x * across ], row [ ( x + step ) * across ], small );

	}

}

void image::piz_pair ( uint16_t& low, uint16_t& high, bool small ) {

	if ( small ) {

		int32_t change = static_cast < int16_t > ( high );
		int32_t first = static_cast < int16_t > ( low ) + ( change & 1 ) + ( change >> 1 );

		low = static_cast < uint16_t > ( first );
		high = static_cast < uint16_t > ( first - change );

		return;

	}

	uint32_t second = ( low - ( static_cast < uint32_t > ( high ) >> 1 ) ) & 0xFFFFu;

	low = static_cast < uint16_t > ( high + second - 0x8000u );
	high = static_cast < uint16_t > ( second );

}