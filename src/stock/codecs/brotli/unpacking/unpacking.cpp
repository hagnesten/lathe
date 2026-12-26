#include "stock/codecs/brotli/unpacking/unpacking.h"
#include "stock/codecs/brotli/words/words.h"
#include "stock/essentials/basics/basics.h"

constexpr uint8_t brotli_order [ 18 ] = { 1, 2, 3, 4, 0, 5, 17, 6, 16, 7, 8, 9, 10, 11, 12, 13, 14, 15 };

constexpr stock::brotli_step brotli_block_steps [ 26 ] = { { 1, 2 }, { 5, 2 }, { 9, 2 }, { 13, 2 }, { 17, 3 }, { 25, 3 }, { 33, 3 }, { 41, 3 }, { 49, 4 }, { 65, 4 }, { 81, 4 }, { 97, 4 }, { 113, 5 }, { 145, 5 }, { 177, 5 }, { 209, 5 }, { 241, 6 }, { 305, 6 }, { 369, 7 }, { 497, 8 }, { 753, 9 }, { 1265, 10 }, { 2289, 11 }, { 4337, 12 }, { 8433, 13 }, { 16625, 24 } };

constexpr stock::brotli_step brotli_fresh_steps [ 24 ] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 1 }, { 8, 1 }, { 10, 2 }, { 14, 2 }, { 18, 3 }, { 26, 3 }, { 34, 4 }, { 50, 4 }, { 66, 5 }, { 98, 5 }, { 130, 6 }, { 194, 7 }, { 322, 8 }, { 578, 9 }, { 1090, 10 }, { 2114, 12 }, { 6210, 14 }, { 22594, 24 } };

constexpr stock::brotli_step brotli_copy_steps [ 24 ] = { { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 }, { 8, 0 }, { 9, 0 }, { 10, 1 }, { 12, 1 }, { 14, 2 }, { 18, 2 }, { 22, 3 }, { 30, 3 }, { 38, 4 }, { 54, 4 }, { 70, 5 }, { 102, 5 }, { 134, 6 }, { 198, 7 }, { 326, 8 }, { 582, 9 }, { 1094, 10 }, { 2118, 24 } };

constexpr uint8_t brotli_fresh_rows [ 11 ] = { 0, 0, 0, 0, 8, 8, 0, 16, 8, 16, 16 };

constexpr uint8_t brotli_copy_rows [ 11 ] = { 0, 8, 0, 8, 0, 8, 16, 0, 16, 8, 16 };

constexpr int8_t brotli_near [ 12 ] = { -1, 1, -2, 2, -3, 3, -1, 1, -2, 2, -3, 3 };

constexpr uint8_t brotli_letter_kinds [ 256 ] = {

	0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 4, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	8, 12, 16, 12, 12, 20, 12, 16, 24, 28, 12, 12, 32, 12, 36, 12, 44, 44, 44, 44, 44, 44, 44, 44, 44, 44, 32, 32, 24, 40, 28, 12,
	12, 48, 52, 52, 52, 48, 52, 52, 52, 48, 52, 52, 52, 52, 52, 48, 52, 52, 52, 52, 52, 48, 52, 52, 52, 52, 52, 24, 12, 28, 12, 12,
	12, 56, 60, 60, 60, 56, 60, 60, 60, 56, 60, 60, 60, 60, 60, 56, 60, 60, 60, 60, 60, 56, 60, 60, 60, 60, 60, 24, 12, 28, 12, 0,
	0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
	0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1,
	2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3,
	2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2, 3

};

bool stock::brotli_code::make ( const uint8_t* lengths, int32_t amount ) {

	int32_t starts [ BROTLI_LENGTH_MOST + 2 ] = { };
	int32_t space = 0;

	only = -1;
	symbols.resize ( amount );

	for ( uint16_t& count : counts )
		count = 0;

	for ( uint16_t& each : fast )
		each = 0;

	for ( int32_t i = 0; i < amount; i++ )
		counts [ lengths [ i ] ]++;

	counts [ 0 ] = 0;

	for ( int32_t i = 1; i <= BROTLI_LENGTH_MOST; i++ ) {

		starts [ i + 1 ] = starts [ i ] + counts [ i ];
		space += counts [ i ] << ( BROTLI_LENGTH_MOST - i );

	}

	if ( space != 1 << BROTLI_LENGTH_MOST )
		return false;

	for ( int32_t i = 0; i < amount; i++ )
		if ( lengths [ i ] > 0 )
			symbols [ starts [ lengths [ i ] ]++ ] = static_cast < uint16_t > ( i );

	int32_t code = 0;
	int32_t at = 0;

	for ( int32_t length = 1; length <= BROTLI_FAST_BITS; length++, code <<= 1 ) {

		for ( int32_t i = 0; i < counts [ length ]; i++, code++, at++ ) {

			int32_t turned = 0;

			for ( int32_t bit = 0; bit < length; bit++ )
				turned |= ( ( code >> bit ) & 1 ) << ( length - 1 - bit );

			for ( ; turned < 1 << BROTLI_FAST_BITS; turned += 1 << length )
				fast [ turned ] = static_cast < uint16_t > ( symbols [ at ] | ( length << 12 ) );

		}

	}

	return true;

}

void stock::brotli_reader::fill ( ) {

	while ( held_bits <= 56 ) {

		if ( at < end )
			held |= static_cast < uint64_t > ( *at++ ) << held_bits;
		else
			spare += 8;

		held_bits += 8;

	}

}

uint32_t stock::brotli_reader::bits ( int32_t amount ) {

	if ( held_bits < amount )
		fill ( );

	uint32_t value = static_cast < uint32_t > ( held & ( ( 1ull << amount ) - 1 ) );

	held >>= amount;
	held_bits -= amount;

	return value;

}

bool stock::brotli_reader::cut ( ) const {

	return spare > held_bits;

}

bool stock::brotli_reader::align ( ) {

	return bits ( held_bits & 7 ) == 0;

}

int32_t stock::brotli_reader::symbol ( const brotli_code& code ) {

	if ( code.only >= 0 )
		return code.only;

	if ( held_bits < BROTLI_LENGTH_MOST )
		fill ( );

	uint16_t quick = code.fast [ held & ( ( 1 << BROTLI_FAST_BITS ) - 1 ) ];

	if ( quick != 0 ) {

		held >>= quick >> 12;
		held_bits -= quick >> 12;

		return quick & 0x0FFF;

	}

	int32_t value = 0;
	int32_t first = 0;
	int32_t from = 0;

	for ( int32_t length = 1; length <= BROTLI_LENGTH_MOST; length++ ) {

		int32_t count = code.counts [ length ];

		value |= static_cast < int32_t > ( ( held >> ( length - 1 ) ) & 1 );

		if ( value - first < count ) {

			held >>= length;
			held_bits -= length;

			return code.symbols [ from + value - first ];

		}

		from += count;
		first = ( first + count ) << 1;
		value <<= 1;

	}

	return 0;

}

int32_t stock::brotli_reader::few ( ) {

	if ( bits ( 1 ) == 0 )
		return 1;

	int32_t amount = static_cast < int32_t > ( bits ( 3 ) );

	return ( 1 << amount ) + 1 + static_cast < int32_t > ( bits ( amount ) );

}

bool stock::brotli_reader::code_simple ( uint8_t* lengths, int32_t symbols ) {

	int32_t wide = 0;
	int32_t count = static_cast < int32_t > ( bits ( 2 ) ) + 1;
	int32_t each [ 4 ] = { };

	while ( ( symbols - 1 ) >> wide != 0 )
		wide++;

	for ( int32_t i = 0; i < count; i++ ) {

		each [ i ] = static_cast < int32_t > ( bits ( wide ) );

		if ( each [ i ] >= symbols || lengths [ each [ i ] ] != 0 )
			return false;

		lengths [ each [ i ] ] = 1;

	}

	if ( count == 1 )
		return true;

	bool leaning = count == 3 || ( count == 4 && bits ( 1 ) != 0 );

	for ( int32_t i = 0; i < count; i++ )
		lengths [ each [ i ] ] = static_cast < uint8_t > ( leaning ? min ( i + 1, count - 1 ) : count / 2 );

	return true;

}

bool stock::brotli_reader::code_lengths ( uint8_t* lengths, int32_t symbols, int32_t skipped ) {

	uint8_t inner [ 18 ] = { };
	int32_t space = 32;
	int32_t used = 0;
	int32_t last = 0;
	brotli_code by;

	for ( int32_t i = skipped; i < 18 && space > 0; i++ ) {

		int32_t value = static_cast < int32_t > ( bits ( 2 ) );
		int32_t length = value == 0 ? 0 : value == 1 ? 4 : value == 2 ? 3 : bits ( 1 ) == 0 ? 2 : bits ( 1 ) == 0 ? 1 : 5;

		inner [ brotli_order [ i ] ] = static_cast < uint8_t > ( length );

		if ( length == 0 )
			continue;

		space -= 32 >> length;
		used++;
		last = brotli_order [ i ];

	}

	if ( used == 1 )
		by.only = last;
	else if ( space != 0 || !by.make ( inner, 18 ) )
		return false;

	int32_t room = 32768;
	int32_t before = 8;
	int32_t repeated = 0;
	int32_t repeating = 0;
	int32_t at = 0;

	while ( at < symbols && room > 0 && !cut ( ) ) {

		int32_t value = symbol ( by );

		if ( value < 16 ) {

			lengths [ at++ ] = static_cast < uint8_t > ( value );
			repeating = 0;

			if ( value == 0 )
				continue;

			before = value;
			room -= 32768 >> value;

			continue;

		}

		int32_t wide = value - 14;
		int32_t old = repeating == value ? repeated : 0;

		repeated = ( old > 0 ? ( old - 2 ) << wide : 0 ) + 3 + static_cast < int32_t > ( bits ( wide ) );
		repeating = value;

		if ( repeated - old > symbols - at )
			return false;

		for ( int32_t i = old; i < repeated; i++ ) {

			lengths [ at++ ] = static_cast < uint8_t > ( value == 16 ? before : 0 );
			room -= value == 16 ? 32768 >> before : 0;

		}

	}

	return room == 0;

}

bool stock::brotli_reader::code ( brotli_code& made, int32_t symbols ) {

	uint8_t lengths [ BROTLI_SYMBOLS_MOST ] = { };
	int32_t skipped = static_cast < int32_t > ( bits ( 2 ) );

	if ( skipped == 1 ? !code_simple ( lengths, symbols ) : !code_lengths ( lengths, symbols, skipped ) )
		return false;

	int32_t used = 0;
	int32_t last = 0;

	for ( int32_t i = 0; i < symbols; i++ ) {

		used += lengths [ i ] > 0;
		last = lengths [ i ] > 0 ? i : last;

	}

	if ( used == 1 ) {

		made.only = last;

		return !cut ( );

	}

	return !cut ( ) && made.make ( lengths, symbols );

}

int64_t stock::brotli_reader::block_length ( brotli_blocks& of ) {

	const brotli_step& step = brotli_block_steps [ symbol ( of.lengths ) ];

	return step.base + static_cast < int64_t > ( bits ( step.extra ) );

}

bool stock::brotli_reader::block_next ( brotli_blocks& of ) {

	if ( of.kinds < 2 )
		return false;

	int32_t which = symbol ( of.which );
	int32_t next = which == 0 ? of.before : which == 1 ? of.now + 1 : which - 2;

	of.before = of.now;
	of.now = next >= of.kinds ? next - of.kinds : next;
	of.left = block_length ( of );

	return !cut ( );

}

bool stock::brotli_reader::map ( list < uint8_t >& made, int32_t amount, int32_t& tree_count ) {

	made.clear ( );
	made.fill ( amount, 0 );
	tree_count = few ( );

	if ( tree_count > BROTLI_TREES_MOST )
		return false;

	if ( tree_count < 2 )
		return !cut ( );

	int32_t runs = bits ( 1 ) != 0 ? static_cast < int32_t > ( bits ( 4 ) ) + 1 : 0;
	brotli_code by;

	if ( !code ( by, tree_count + runs ) )
		return false;

	for ( int32_t i = 0; i < amount; ) {

		int32_t value = symbol ( by );

		if ( cut ( ) )
			return false;

		if ( value > runs )
			made [ i ] = static_cast < uint8_t > ( value - runs );

		if ( value == 0 || value > runs ) {

			i++;

			continue;

		}

		i += ( 1 << value ) + static_cast < int32_t > ( bits ( value ) );

		if ( i > amount )
			return false;

	}

	if ( bits ( 1 ) == 0 )
		return !cut ( );

	uint8_t order [ BROTLI_TREES_MOST ];

	for ( int32_t i = 0; i < BROTLI_TREES_MOST; i++ )
		order [ i ] = static_cast < uint8_t > ( i );

	for ( uint8_t& each : made ) {

		int32_t from = each;
		uint8_t value = order [ from ];

		for ( ; from > 0; from-- )
			order [ from ] = order [ from - 1 ];

		order [ 0 ] = value;
		each = value;

	}

	return !cut ( );

}

int32_t stock::brotli_reader::context ( ) const {

	int64_t made = out->count ( ) - start;
	uint8_t one = made > 0 ? ( *out ) [ out->count ( ) - 1 ] : 0;
	uint8_t two = made > 1 ? ( *out ) [ out->count ( ) - 2 ] : 0;

	switch ( modes [ blocks [ 0 ].now ] ) {

		case 0: return one & 63;
		case 1: return one >> 2;
		case 2: return brotli_letter_kinds [ one ] | ( two >= 224 ? 2 : two >= 'a' && two <= 'z' ? 3 : ( two >= 'A' && two <= 'Z' ) || ( two >= '0' && two <= '9' ) ? 2 : two > 32 && two < 127 ? 1 : 0 );

	}

	int32_t first = one == 0 ? 0 : one < 16 ? 1 : one < 64 ? 2 : one < 128 ? 3 : one < 192 ? 4 : one < 240 ? 5 : one < 255 ? 6 : 7;
	int32_t second = two == 0 ? 0 : two < 16 ? 1 : two < 64 ? 2 : two < 128 ? 3 : two < 192 ? 4 : two < 240 ? 5 : two < 255 ? 6 : 7;

	return first << 3 | second;

}

int64_t stock::brotli_reader::distance ( int32_t length, bool& fresh ) {

	brotli_blocks& of = blocks [ 2 ];

	if ( of.left == 0 && !block_next ( of ) )
		return -1;

	of.left--;

	int32_t which = symbol ( trees [ 2 ] [ maps [ 1 ] [ of.now * 4 + min ( length, 5 ) - 2 ] ] );

	fresh = which != 0;

	if ( which < 4 )
		return recent [ ( recent_at - which ) & 3 ];

	if ( which < 16 )
		return recent [ ( recent_at - ( which >= 10 ? 1 : 0 ) ) & 3 ] + brotli_near [ which - 4 ];

	if ( which < 16 + direct )
		return which - 15;

	int32_t code = which - direct - 16;
	int32_t wide = 1 + ( code >> ( after_bits + 1 ) );
	int64_t high = ( ( 2ll + ( ( code >> after_bits ) & 1 ) ) << wide ) - 4;

	return ( ( high + bits ( wide ) ) << after_bits ) + ( code & ( ( 1 << after_bits ) - 1 ) ) + direct + 1;

}

bool stock::brotli_reader::copy ( int64_t distance, int32_t length, int64_t& left, bool fresh ) {

	int64_t reach = min ( window, static_cast < int64_t > ( out->count ( ) ) - start );

	if ( distance <= 0 )
		return false;

	if ( distance > reach ) {

		uint8_t word [ BROTLI_WORD_MOST ];

		if ( words.empty ( ) && !brotli_words_open ( words ) )
			return false;

		int32_t made = brotli_word ( words, length, distance - reach - 1, word );

		if ( made < 0 || made > left )
			return false;

		out->add ( word, made );
		left -= made;

		return true;

	}

	if ( length > left )
		return false;

	if ( fresh ) {

		recent_at = ( recent_at + 1 ) & 3;
		recent [ recent_at ] = distance;

	}

	int32_t to = out->count ( );
	int32_t from = to - static_cast < int32_t > ( distance );

	out->resize ( to + length );
	left -= length;

	uint8_t* bytes = out->data ( );

	for ( int32_t i = 0; i < length; i++ )
		bytes [ to + i ] = bytes [ from + i ];

	return true;

}

bool stock::brotli_reader::settle ( ) {

	for ( brotli_blocks& of : blocks ) {

		of.now = 0;
		of.before = 1;
		of.left = 1ll << 40;
		of.kinds = few ( );
		of.which = brotli_code ( );
		of.lengths = brotli_code ( );

		if ( of.kinds > BROTLI_TREES_MOST )
			return false;

		if ( of.kinds < 2 )
			continue;

		if ( !code ( of.which, of.kinds + 2 ) || !code ( of.lengths, 26 ) )
			return false;

		of.left = block_length ( of );

	}

	after_bits = static_cast < int32_t > ( bits ( 2 ) );
	direct = static_cast < int32_t > ( bits ( 4 ) ) << after_bits;
	modes.clear ( );

	for ( int32_t i = 0; i < blocks [ 0 ].kinds; i++ )
		modes.push ( static_cast < uint8_t > ( bits ( 2 ) ) );

	int32_t counts [ BROTLI_KINDS ] = { 1, blocks [ 1 ].kinds, 1 };
	int32_t symbols [ BROTLI_KINDS ] = { 256, BROTLI_SYMBOLS_MOST, 16 + direct + ( 48 << after_bits ) };

	if ( !map ( maps [ 0 ], blocks [ 0 ].kinds * 64, counts [ 0 ] ) || !map ( maps [ 1 ], blocks [ 2 ].kinds * 4, counts [ 2 ] ) )
		return false;

	for ( int32_t i = 0; i < BROTLI_KINDS; i++ ) {

		trees [ i ].clear ( );
		trees [ i ].resize ( counts [ i ] );

		for ( brotli_code& each : trees [ i ] )
			if ( !code ( each, symbols [ i ] ) )
				return false;

	}

	return !cut ( );

}

bool stock::brotli_reader::block ( int64_t left ) {

	if ( !settle ( ) )
		return false;

	while ( left > 0 ) {

		if ( cut ( ) || ( blocks [ 1 ].left == 0 && !block_next ( blocks [ 1 ] ) ) )
			return false;

		blocks [ 1 ].left--;

		int32_t which = symbol ( trees [ 1 ] [ blocks [ 1 ].now ] );
		const brotli_step& fresh = brotli_fresh_steps [ brotli_fresh_rows [ which >> 6 ] + ( ( which >> 3 ) & 7 ) ];
		const brotli_step& copied = brotli_copy_steps [ brotli_copy_rows [ which >> 6 ] + ( which & 7 ) ];
		int64_t letters = fresh.base + static_cast < int64_t > ( bits ( fresh.extra ) );
		int32_t length = copied.base + static_cast < int32_t > ( bits ( copied.extra ) );

		if ( letters > left )
			return false;

		left -= letters;

		for ( ; letters > 0; letters-- ) {

			if ( cut ( ) || ( blocks [ 0 ].left == 0 && !block_next ( blocks [ 0 ] ) ) )
				return false;

			blocks [ 0 ].left--;
			out->push ( static_cast < uint8_t > ( symbol ( trees [ 0 ] [ maps [ 0 ] [ blocks [ 0 ].now * 64 + context ( ) ] ] ) ) );

		}

		if ( left == 0 )
			break;

		bool renewed = false;
		int64_t far = which < 128 ? recent [ recent_at ] : distance ( length, renewed );

		if ( !copy ( far, length, left, renewed ) )
			return false;

	}

	return !cut ( );

}

bool stock::brotli_reader::stored ( int64_t length ) {

	if ( !align ( ) )
		return false;

	for ( ; length > 0 && held_bits > 0 && !cut ( ); length-- )
		out->push ( static_cast < uint8_t > ( bits ( 8 ) ) );

	if ( cut ( ) || length > end - at )
		return false;

	out->add ( at, static_cast < int32_t > ( length ) );
	at += length;

	return true;

}

bool stock::brotli_reader::read ( ) {

	int32_t wide = 16;

	if ( bits ( 1 ) != 0 ) {

		wide = static_cast < int32_t > ( bits ( 3 ) );
		wide = wide > 0 ? 17 + wide : static_cast < int32_t > ( bits ( 3 ) );
		wide = wide == 0 ? 17 : wide < 8 ? 8 + wide : wide;

	}

	if ( wide == 9 )
		return false;

	window = ( 1ll << wide ) - BROTLI_WINDOW_SPARE;
	start = out->count ( );

	for ( ; ; ) {

		bool last = bits ( 1 ) != 0;

		if ( last && bits ( 1 ) != 0 )
			return align ( ) && !cut ( );

		int32_t parts = static_cast < int32_t > ( bits ( 2 ) ) + 4;

		if ( parts == 7 ) {

			if ( last || bits ( 1 ) != 0 )
				return false;

			int32_t bytes = static_cast < int32_t > ( bits ( 2 ) );
			int64_t skipped = bytes > 0 ? static_cast < int64_t > ( bits ( bytes * 8 ) ) + 1 : 0;

			if ( !align ( ) )
				return false;

			for ( ; skipped > 0 && held_bits > 0 && !cut ( ); skipped-- )
				bits ( 8 );

			if ( cut ( ) || skipped > end - at )
				return false;

			at += skipped;

			continue;

		}

		int64_t length = static_cast < int64_t > ( bits ( parts * 4 ) ) + 1;

		if ( cut ( ) || ( parts > 4 && ( length - 1 ) >> ( parts * 4 - 4 ) == 0 ) || length > most - ( out->count ( ) - start ) )
			return false;

		bool fine = !last && bits ( 1 ) != 0 ? stored ( length ) : block ( length );

		if ( !fine )
			return false;

		if ( last )
			return align ( ) && !cut ( );

	}

}

bool stock::brotli_unpack ( const uint8_t* from, int64_t size, int64_t most, list < uint8_t >& out ) {

	brotli_reader reader;

	reader.at = from;
	reader.end = from + size;
	reader.most = most;
	reader.out = &out;

	return reader.read ( );

}