#include "image/webp/lossless/lossless.h"
#include "image/webp/transforms/transforms.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"

bool image::webp_lossless_size ( const uint8_t* bytes, int64_t size, int32_t& width, int32_t& height ) {

	if ( size < WEBP_LOSSLESS_HEAD || bytes [ 0 ] != WEBP_LOSSLESS_MARK )
		return false;

	uint32_t head = stock::read_le32 ( bytes + 1 );

	width = static_cast < int32_t > ( head & 0x3FFF ) + 1;
	height = static_cast < int32_t > ( head >> 14 & 0x3FFF ) + 1;

	return head >> 29 == 0;

}

bool image::webp_lossless_unpack ( const uint8_t* bytes, int64_t size, int32_t width, int32_t height, stock::list < uint32_t >& out ) {

	stock::inflate_bits bits;
	stock::list < webp_transform > transforms;
	int32_t stored = width;
	uint32_t more = 0;

	bits.at = bytes;
	bits.end = bytes + size;

	if ( !bits.take ( 1, more ) )
		return false;

	while ( more != 0 ) {

		webp_transform made;

		if ( !webp_transform_read ( bits, stored, height, made ) )
			return false;

		for ( const webp_transform& one : transforms )
			if ( one.kind == made.kind )
				return false;

		if ( made.kind == webp_transform_kind::PALETTE )
			stored = webp_blocks ( stored, made.bits );

		transforms.push ( stock::move ( made ) );

		if ( !bits.take ( 1, more ) )
			return false;

	}

	if ( !webp_entropy ( bits, stored, height, true, out ) )
		return false;

	for ( int32_t i = transforms.count ( ) - 1; i >= 0; i-- )
		webp_transform_undo ( transforms [ i ], height, out );

	return true;

}

bool image::webp_entropy ( stock::inflate_bits& bits, int32_t width, int32_t height, bool whole, stock::list < uint32_t >& out ) {

	int64_t wanted = static_cast < int64_t > ( width ) * height;
	int32_t group_bits = 0;
	int32_t groups = 1;
	int32_t cached = 0;
	uint32_t flag = 0;
	uint32_t value = 0;
	stock::list < uint32_t > places;
	stock::list < uint32_t > cache;
	webp_codes codes;

	if ( !bits.take ( 1, flag ) )
		return false;

	if ( flag != 0 ) {

		if ( !bits.take ( 4, value ) || value == 0 || value > WEBP_CACHE_BITS_MOST )
			return false;

		cached = static_cast < int32_t > ( value );
		cache.fill ( 1 << cached, 0 );

	}

	if ( whole && !bits.take ( 1, flag ) )
		return false;

	if ( whole && flag != 0 ) {

		if ( !bits.take ( 3, value ) )
			return false;

		group_bits = static_cast < int32_t > ( value ) + 2;

		if ( !webp_entropy ( bits, webp_blocks ( width, group_bits ), webp_blocks ( height, group_bits ), false, places ) )
			return false;

		for ( uint32_t& place : places ) {

			place = place >> 8 & 0xFFFF;
			groups = stock::max ( groups, static_cast < int32_t > ( place ) + 1 );

		}

	}

	for ( int32_t i = 0; i < groups; i++ )
		if ( !codes.read ( bits, WEBP_LITERALS + WEBP_LENGTHS + ( cached > 0 ? 1 << cached : 0 ) ) || !codes.read ( bits, WEBP_LITERALS ) || !codes.read ( bits, WEBP_LITERALS ) || !codes.read ( bits, WEBP_LITERALS ) || !codes.read ( bits, WEBP_DISTANCES ) )
			return false;

	int32_t across = webp_blocks ( width, group_bits );
	int32_t x = 0;
	int32_t y = 0;

	out.clear ( );
	out.reserve ( static_cast < int32_t > ( stock::min ( wanted, static_cast < int64_t > ( WEBP_RESERVE_MOST ) ) ) );

	while ( out.count ( ) < wanted ) {

		int32_t first = places.empty ( ) ? 0 : static_cast < int32_t > ( places [ ( y >> group_bits ) * across + ( x >> group_bits ) ] ) * WEBP_CODES_A_GROUP;
		int32_t begins = out.count ( );
		int32_t symbol = 0;

		if ( !codes.symbol ( bits, first, symbol ) )
			return false;

		if ( symbol < WEBP_LITERALS ) {

			int32_t red = 0;
			int32_t blue = 0;
			int32_t alpha = 0;

			if ( !codes.symbol ( bits, first + 1, red ) || !codes.symbol ( bits, first + 2, blue ) || !codes.symbol ( bits, first + 3, alpha ) )
				return false;

			out.push ( static_cast < uint32_t > ( alpha ) << 24 | static_cast < uint32_t > ( red << 16 | symbol << 8 | blue ) );

		} else if ( symbol < WEBP_LITERALS + WEBP_LENGTHS ) {

			int32_t length = 0;
			int32_t distance = 0;

			if ( !webp_amount ( bits, symbol - WEBP_LITERALS, length ) || !codes.symbol ( bits, first + 4, symbol ) || !webp_amount ( bits, symbol, distance ) )
				return false;

			distance = webp_distance ( distance, width );

			if ( distance > begins || length > wanted - begins )
				return false;

			for ( int32_t i = 0; i < length; i++ )
				out.push ( static_cast < uint32_t > ( out [ begins + i - distance ] ) );

		} else {

			out.push ( static_cast < uint32_t > ( cache [ symbol - WEBP_LITERALS - WEBP_LENGTHS ] ) );

		}

		for ( int32_t i = begins; i < out.count ( ); i++ ) {

			if ( cached > 0 )
				cache [ static_cast < int32_t > ( out [ i ] * 0x1E35A7BDu >> ( 32 - cached ) ) ] = out [ i ];

			if ( ++x == width ) {

				x = 0;
				y++;

			}

		}

	}

	return true;

}

bool image::webp_amount ( stock::inflate_bits& bits, int32_t prefix, int32_t& out ) {

	uint32_t extra = 0;

	out = prefix + 1;

	if ( prefix < 4 )
		return true;

	int32_t count = ( prefix - 2 ) >> 1;

	if ( !bits.take ( count, extra ) )
		return false;

	out = ( ( 2 + ( prefix & 1 ) ) << count ) + static_cast < int32_t > ( extra ) + 1;

	return true;

}

int32_t image::webp_distance ( int32_t code, int32_t width ) {

	const int8_t near [ WEBP_NEAR_DISTANCES ] [ 2 ] = {

		{ 0, 1 }, { 1, 0 }, { 1, 1 }, { -1, 1 }, { 0, 2 }, { 2, 0 }, { 1, 2 }, { -1, 2 }, { 2, 1 }, { -2, 1 }, { 2, 2 }, { -2, 2 },
		{ 0, 3 }, { 3, 0 }, { 1, 3 }, { -1, 3 }, { 3, 1 }, { -3, 1 }, { 2, 3 }, { -2, 3 }, { 3, 2 }, { -3, 2 }, { 0, 4 }, { 4, 0 },
		{ 1, 4 }, { -1, 4 }, { 4, 1 }, { -4, 1 }, { 3, 3 }, { -3, 3 }, { 2, 4 }, { -2, 4 }, { 4, 2 }, { -4, 2 }, { 0, 5 }, { 3, 4 },
		{ -3, 4 }, { 4, 3 }, { -4, 3 }, { 5, 0 }, { 1, 5 }, { -1, 5 }, { 5, 1 }, { -5, 1 }, { 2, 5 }, { -2, 5 }, { 5, 2 }, { -5, 2 },
		{ 4, 4 }, { -4, 4 }, { 3, 5 }, { -3, 5 }, { 5, 3 }, { -5, 3 }, { 0, 6 }, { 6, 0 }, { 1, 6 }, { -1, 6 }, { 6, 1 }, { -6, 1 },
		{ 2, 6 }, { -2, 6 }, { 6, 2 }, { -6, 2 }, { 4, 5 }, { -4, 5 }, { 5, 4 }, { -5, 4 }, { 3, 6 }, { -3, 6 }, { 6, 3 }, { -6, 3 },
		{ 0, 7 }, { 7, 0 }, { 1, 7 }, { -1, 7 }, { 5, 5 }, { -5, 5 }, { 7, 1 }, { -7, 1 }, { 4, 6 }, { -4, 6 }, { 6, 4 }, { -6, 4 },
		{ 2, 7 }, { -2, 7 }, { 7, 2 }, { -7, 2 }, { 3, 7 }, { -3, 7 }, { 7, 3 }, { -7, 3 }, { 5, 6 }, { -5, 6 }, { 6, 5 }, { -6, 5 },
		{ 8, 0 }, { 4, 7 }, { -4, 7 }, { 7, 4 }, { -7, 4 }, { 8, 1 }, { 8, 2 }, { 6, 6 }, { -6, 6 }, { 8, 3 }, { 5, 7 }, { -5, 7 },
		{ 7, 5 }, { -7, 5 }, { 8, 4 }, { 6, 7 }, { -6, 7 }, { 7, 6 }, { -7, 6 }, { 8, 5 }, { 7, 7 }, { -7, 7 }, { 8, 6 }, { 8, 7 }

	};

	if ( code > WEBP_NEAR_DISTANCES )
		return code - WEBP_NEAR_DISTANCES;

	return stock::max ( near [ code - 1 ] [ 0 ] + near [ code - 1 ] [ 1 ] * width, 1 );

}

int32_t image::webp_blocks ( int32_t side, int32_t bits ) {

	return ( side + ( 1 << bits ) - 1 ) >> bits;

}

bool image::webp_codes::read ( stock::inflate_bits& bits, int32_t symbols ) {

	stock::list < uint8_t > lengths;
	uint32_t simple = 0;
	uint32_t two = 0;
	uint32_t wide = 0;
	uint32_t symbol = 0;

	lengths.fill ( symbols, 0 );

	if ( !bits.take ( 1, simple ) )
		return false;

	if ( simple == 0 )
		return read_lengths ( bits, lengths ) && add ( lengths );

	if ( !bits.take ( 1, two ) || !bits.take ( 1, wide ) || !bits.take ( wide != 0 ? 8 : 1, symbol ) || symbol >= static_cast < uint32_t > ( symbols ) )
		return false;

	lengths [ static_cast < int32_t > ( symbol ) ] = 1;

	if ( two != 0 ) {

		if ( !bits.take ( 8, symbol ) || symbol >= static_cast < uint32_t > ( symbols ) )
			return false;

		lengths [ static_cast < int32_t > ( symbol ) ] = 1;

	}

	return add ( lengths );

}

bool image::webp_codes::read_lengths ( stock::inflate_bits& bits, stock::list < uint8_t >& lengths ) {

	const uint8_t order [ INFLATE_ORDER_SYMBOLS ] = { 17, 18, 0, 1, 2, 3, 4, 5, 16, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
	webp_codes first;
	stock::list < uint8_t > sizes;
	uint32_t count = 0;
	uint32_t value = 0;
	int32_t left = lengths.count ( );
	uint8_t before = 8;

	sizes.fill ( INFLATE_ORDER_SYMBOLS, 0 );

	if ( !bits.take ( 4, count ) )
		return false;

	for ( uint32_t i = 0; i < count + 4; i++ ) {

		if ( !bits.take ( 3, value ) )
			return false;

		sizes [ order [ i ] ] = static_cast < uint8_t > ( value );

	}

	if ( !first.add ( sizes ) || !bits.take ( 1, value ) )
		return false;

	if ( value != 0 ) {

		if ( !bits.take ( 3, value ) || !bits.take ( 2 + static_cast < int32_t > ( value ) * 2, value ) || value + 2 > static_cast < uint32_t > ( left ) )
			return false;

		left = static_cast < int32_t > ( value ) + 2;

	}

	for ( int32_t at = 0; at < lengths.count ( ) && left > 0; left-- ) {

		int32_t symbol = 0;

		if ( !first.symbol ( bits, 0, symbol ) )
			return false;

		if ( symbol < 16 ) {

			lengths [ at++ ] = static_cast < uint8_t > ( symbol );

			if ( symbol != 0 )
				before = static_cast < uint8_t > ( symbol );

			continue;

		}

		if ( !bits.take ( symbol == 16 ? 2 : symbol == 17 ? 3 : 7, value ) )
			return false;

		int32_t repeat = static_cast < int32_t > ( value ) + ( symbol == 18 ? 11 : 3 );

		if ( repeat > lengths.count ( ) - at )
			return false;

		for ( int32_t i = 0; i < repeat; i++ )
			lengths [ at++ ] = symbol == 16 ? before : static_cast < uint8_t > ( 0 );

	}

	return true;

}

bool image::webp_codes::add ( const stock::list < uint8_t >& lengths ) {

	webp_code made;
	int32_t starts [ WEBP_CODE_LENGTH_MOST + 2 ] = { };
	int32_t next [ WEBP_CODE_LENGTH_MOST + 2 ] = { };
	int32_t used = 0;
	int32_t longest = 0;
	int32_t room = 1 << WEBP_CODE_LENGTH_MOST;

	for ( int32_t i = 0; i < lengths.count ( ); i++ ) {

		int32_t length = lengths [ i ];

		if ( length == 0 )
			continue;

		made.counts [ length ]++;
		made.single = i;
		longest = stock::max ( longest, length );
		room -= 1 << ( WEBP_CODE_LENGTH_MOST - length );
		used++;

	}

	if ( used == 0 || ( used > 1 && room != 0 ) )
		return false;

	if ( used == 1 ) {

		codes.push ( made );

		return true;

	}

	made.single = -1;
	made.bits = stock::min ( longest, WEBP_CODE_FAST_BITS );
	made.fast = fast.count ( );
	made.sorted = sorted.count ( );
	fast.resize ( made.fast + ( 1 << made.bits ) );
	sorted.resize ( made.sorted + used );

	for ( int32_t i = 0; i < 1 << made.bits; i++ )
		fast [ made.fast + i ] = 0;

	for ( int32_t length = 1; length <= WEBP_CODE_LENGTH_MOST; length++ ) {

		starts [ length + 1 ] = starts [ length ] + made.counts [ length ];
		next [ length + 1 ] = ( next [ length ] + made.counts [ length ] ) << 1;

	}

	for ( int32_t i = 0; i < lengths.count ( ); i++ ) {

		int32_t length = lengths [ i ];

		if ( length == 0 )
			continue;

		sorted [ made.sorted + starts [ length ]++ ] = static_cast < uint16_t > ( i );

		int32_t code = stock::huffman_reverse ( static_cast < uint16_t > ( next [ length ]++ ), length );

		for ( int32_t slot = code; length <= made.bits && slot < 1 << made.bits; slot += 1 << length )
			fast [ made.fast + slot ] = static_cast < uint16_t > ( i << 4 | length );

	}

	codes.push ( made );

	return true;

}

bool image::webp_codes::symbol ( stock::inflate_bits& bits, int32_t which, int32_t& out ) const {

	const webp_code& code = codes [ which ];

	out = code.single;

	if ( out >= 0 )
		return true;

	if ( bits.count < WEBP_CODE_LENGTH_MOST )
		bits.fill ( );

	int32_t entry = fast [ code.fast + static_cast < int32_t > ( bits.held & ( ( 1ull << code.bits ) - 1 ) ) ];
	int32_t length = entry & 15;

	out = entry >> 4;

	if ( length == 0 ) {

		int32_t value = 0;
		int32_t first = 0;
		int32_t index = 0;

		while ( true ) {

			if ( ++length > WEBP_CODE_LENGTH_MOST )
				return false;

			value |= static_cast < int32_t > ( bits.held >> ( length - 1 ) & 1 );

			int32_t count = code.counts [ length ];

			if ( value - first < count )
				break;

			index += count;
			first = ( first + count ) << 1;
			value <<= 1;

		}

		out = sorted [ code.sorted + index + value - first ];

	}

	if ( length > bits.count )
		return false;

	bits.held >>= length;
	bits.count -= length;

	return true;

}