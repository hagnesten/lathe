#include "sound/formats/flac/frames/frames.h"
#include "stock/essentials/bits/bits.h"

bool sound::flac_frame ( bit_reader& from, const flac_facts& facts, flac_block& out ) {

	int64_t start = from.at >> 3;

	if ( !flac_heading ( from, facts, out ) )
		return false;

	for ( int32_t c = 0; c < facts.channels; c++ ) {

		bool side = out.arrangement == FLAC_SIDE_RIGHT ? c == 0 : out.arrangement >= FLAC_LEFT_SIDE && c == 1;

		out.samples [ c ].resize ( out.frames );

		if ( !flac_channel ( from, out.bits + ( side ? 1 : 0 ), out.frames, out.samples [ c ].data ( ) ) )
			return false;

	}

	from.at = ( from.at + 7 ) & ~7ll;

	int64_t end = from.at >> 3;
	uint32_t sum = bits_take ( from, 16 );

	if ( bits_spent ( from ) || flac_sum_16 ( from.bytes + start, end - start ) != sum )
		return false;

	flac_unmix ( out );

	return true;

}

bool sound::flac_heading ( bit_reader& from, const flac_facts& facts, flac_block& out ) {

	constexpr int32_t depths [ 8 ] = { 0, 8, 12, -1, 16, 20, 24, 32 };
	int64_t start = from.at >> 3;

	if ( bits_take ( from, 15 ) != 0x7ffc )
		return false;

	bits_take ( from, 1 );

	uint32_t size_code = bits_take ( from, 4 );
	uint32_t rate_code = bits_take ( from, 4 );
	uint32_t depth_code = 0;

	out.arrangement = static_cast < int32_t > ( bits_take ( from, 4 ) );
	depth_code = bits_take ( from, 3 );

	if ( bits_take ( from, 1 ) != 0 || size_code == 0 || rate_code == 15 || depths [ depth_code ] < 0 || out.arrangement > FLAC_MIDDLE_SIDE )
		return false;

	int32_t number_bytes = stock::leading_zeros ( ~bits_peek ( from ) );

	if ( number_bytes == 1 || number_bytes > 7 )
		return false;

	from.at += 8 * ( number_bytes == 0 ? 1 : number_bytes );

	if ( size_code == 1 )
		out.frames = 192;
	else if ( size_code <= 5 )
		out.frames = 576 << ( size_code - 2 );
	else if ( size_code <= 7 )
		out.frames = static_cast < int32_t > ( bits_take ( from, size_code == 6 ? 8 : 16 ) ) + 1;
	else
		out.frames = 256 << ( size_code - 8 );

	if ( rate_code >= 12 )
		bits_take ( from, rate_code == 12 ? 8 : 16 );

	int64_t end = from.at >> 3;
	uint32_t sum = bits_take ( from, 8 );

	if ( bits_spent ( from ) || flac_sum_8 ( from.bytes + start, end - start ) != sum )
		return false;

	int32_t channels = out.arrangement >= FLAC_LEFT_SIDE ? 2 : out.arrangement + 1;

	out.bits = depth_code == 0 ? facts.bits : depths [ depth_code ];

	return channels == facts.channels;

}

bool sound::flac_channel ( bit_reader& from, int32_t bits, int32_t count, int64_t* out ) {

	constexpr int32_t fixed [ 5 ] [ 4 ] = { { }, { 1 }, { 2, -1 }, { 3, -3, 1 }, { 4, -6, 4, -1 } };
	uint32_t zero = bits_take ( from, 1 );
	int32_t kind = static_cast < int32_t > ( bits_take ( from, 6 ) );
	int64_t wasted = 0;

	if ( bits_take ( from, 1 ) != 0 ) {

		if ( !bits_zeros ( from, wasted ) )
			return false;

		wasted++;

	}

	if ( zero != 0 || wasted >= bits )
		return false;

	bits -= static_cast < int32_t > ( wasted );

	if ( kind == 0 ) {

		int64_t value = bits_take_signed ( from, bits );

		for ( int32_t i = 0; i < count; i++ )
			out [ i ] = value;

	} else if ( kind == 1 ) {

		for ( int32_t i = 0; i < count; i++ )
			out [ i ] = bits_take_signed ( from, bits );

	} else if ( kind >= 8 && kind <= 12 ) {

		if ( !flac_predict ( from, bits, count, kind - 8, fixed [ kind - 8 ], 0, out ) )
			return false;

	} else if ( kind >= 32 ) {

		if ( !flac_predict ( from, bits, count, kind - 31, nullptr, 0, out ) )
			return false;

	} else
		return false;

	if ( wasted > 0 )
		for ( int32_t i = 0; i < count; i++ )
			out [ i ] *= 1ll << wasted;

	return !bits_spent ( from );

}

bool sound::flac_predict ( bit_reader& from, int32_t bits, int32_t count, int32_t order, const int32_t* weights, int32_t shift, int64_t* out ) {

	int32_t read [ FLAC_ORDER_MOST ] = { };
	int64_t top = 1ll << ( bits - 1 );

	if ( order > count )
		return false;

	for ( int32_t i = 0; i < order; i++ )
		out [ i ] = bits_take_signed ( from, bits );

	if ( !weights ) {

		int32_t width = static_cast < int32_t > ( bits_take ( from, 4 ) ) + 1;

		shift = static_cast < int32_t > ( bits_take_signed ( from, 5 ) );

		if ( width == 16 || shift < 0 )
			return false;

		for ( int32_t i = 0; i < order; i++ )
			read [ i ] = static_cast < int32_t > ( bits_take_signed ( from, width ) );

		weights = read;

	}

	if ( !flac_leftovers ( from, count, order, out ) )
		return false;

	for ( int32_t i = order; i < count; i++ ) {

		int64_t sum = 0;

		for ( int32_t k = 0; k < order; k++ )
			sum += weights [ k ] * out [ i - 1 - k ];

		out [ i ] += sum >> shift;

		if ( out [ i ] < -top || out [ i ] >= top )
			return false;

	}

	return true;

}

bool sound::flac_leftovers ( bit_reader& from, int32_t count, int32_t order, int64_t* out ) {

	uint32_t method = bits_take ( from, 2 );
	int32_t parts = 1 << bits_take ( from, 4 );
	int32_t width = method == 0 ? 4 : 5;
	int32_t each = count / parts;
	int32_t at = order;

	if ( method > 1 || each * parts != count || each < order )
		return false;

	for ( int32_t part = 1; part <= parts; part++ ) {

		int32_t low = static_cast < int32_t > ( bits_take ( from, width ) );
		int32_t end = part * each;

		if ( low == ( 1 << width ) - 1 ) {

			int32_t bits = static_cast < int32_t > ( bits_take ( from, 5 ) );

			for ( ; at < end; at++ )
				out [ at ] = bits_take_signed ( from, bits );

		}

		for ( ; at < end; at++ ) {

			int64_t high = 0;

			if ( !bits_zeros ( from, high ) || high >> ( 32 - low ) != 0 )
				return false;

			int64_t folded = high << low | bits_take ( from, low );

			out [ at ] = folded >> 1 ^ -( folded & 1 );

		}

		if ( bits_spent ( from ) )
			return false;

	}

	return true;

}

void sound::flac_unmix ( flac_block& block ) {

	if ( block.arrangement < FLAC_LEFT_SIDE )
		return;

	int64_t* first = block.samples [ 0 ].data ( );
	int64_t* second = block.samples [ 1 ].data ( );

	for ( int32_t i = 0; i < block.frames; i++ ) {

		if ( block.arrangement == FLAC_LEFT_SIDE )
			second [ i ] = first [ i ] - second [ i ];
		else if ( block.arrangement == FLAC_SIDE_RIGHT )
			first [ i ] += second [ i ];
		else {

			int64_t sum = first [ i ] * 2 + ( second [ i ] & 1 );
			int64_t side = second [ i ];

			first [ i ] = ( sum + side ) >> 1;
			second [ i ] = ( sum - side ) >> 1;

		}

	}

}

uint8_t sound::flac_sum_8 ( const uint8_t* bytes, int64_t size ) {

	uint32_t sum = 0;

	for ( int64_t i = 0; i < size; i++ ) {

		sum ^= bytes [ i ];

		for ( int32_t bit = 0; bit < 8; bit++ )
			sum = sum & 0x80 ? ( sum << 1 ^ 0x07 ) & 0xff : sum << 1;

	}

	return static_cast < uint8_t > ( sum );

}

uint16_t sound::flac_sum_16 ( const uint8_t* bytes, int64_t size ) {

	uint16_t table [ 256 ];
	uint32_t sum = 0;

	for ( uint32_t i = 0; i < 256; i++ ) {

		uint32_t entry = i << 8;

		for ( int32_t bit = 0; bit < 8; bit++ )
			entry = entry & 0x8000 ? ( entry << 1 ^ 0x8005 ) & 0xffff : entry << 1;

		table [ i ] = static_cast < uint16_t > ( entry );

	}

	for ( int64_t i = 0; i < size; i++ )
		sum = ( sum << 8 & 0xffff ) ^ table [ sum >> 8 ^ bytes [ i ] ];

	return static_cast < uint16_t > ( sum );

}