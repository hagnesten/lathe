#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/codecs/adler/adler.h"
#include "stock/codecs/crc/crc.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/endian/endian.h"

constinit const stock::deflate_lookup stock::deflate_table = stock::deflate_lookup_make ( );

void stock::deflate_bits_out::put ( uint32_t value, int32_t amount ) {

	held |= static_cast < uint64_t > ( value ) << count;
	count += amount;

	if ( count < 32 )
		return;

	uint8_t four [ 4 ];

	write_le32 ( four, static_cast < uint32_t > ( held ) );
	out->add ( four, 4 );
	held >>= 32;
	count -= 32;

}

void stock::deflate_bits_out::align ( ) {

	while ( count > 0 ) {

		out->push ( static_cast < uint8_t > ( held ) );
		held >>= 8;
		count = count > 8 ? count - 8 : 0;

	}

	held = 0;

}

void stock::deflate_code::build ( const int32_t* counts, int32_t symbols, int32_t limit ) {

	int32_t counted [ DEFLATE_LENGTH_SYMBOLS + 2 ] = { };

	bytes_copy ( counted, counts, static_cast < int64_t > ( symbols ) * sizeof ( int32_t ) );
	deflate_two_at_least ( counted, symbols );
	bytes_zero ( lengths, sizeof ( lengths ) );
	huffman_lengths ( counted, symbols, limit, lengths );
	reverse ( symbols );

}

void stock::deflate_code::fixed_lengths ( ) {

	for ( int32_t i = 0; i < DEFLATE_LENGTH_SYMBOLS + 2; i++ )
		lengths [ i ] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8;

	reverse ( DEFLATE_LENGTH_SYMBOLS + 2 );

}

void stock::deflate_code::fixed_distances ( ) {

	bytes_zero ( lengths, sizeof ( lengths ) );
	bytes_fill ( lengths, 5, 32 );
	reverse ( 32 );

}

void stock::deflate_code::reverse ( int32_t symbols ) {

	huffman_codes ( lengths, symbols, codes );

	for ( int32_t i = 0; i < symbols; i++ )
		codes [ i ] = huffman_reverse ( codes [ i ], lengths [ i ] );

}

int32_t stock::deflate_distance_symbol ( int32_t distance ) {

	int32_t value = distance - 1;

	if ( value < 4 )
		return value;

	int32_t top = 31 - __builtin_clz ( static_cast < uint32_t > ( value ) );

	return top * 2 + ( ( value >> ( top - 1 ) ) & 1 );

}

void stock::deflate_two_at_least ( int32_t* counts, int32_t symbols ) {

	int32_t used = 0;

	for ( int32_t i = 0; i < symbols; i++ )
		used += counts [ i ] > 0 ? 1 : 0;

	for ( int32_t i = 0; i < symbols && used < 2; i++ ) {

		if ( counts [ i ] > 0 )
			continue;

		counts [ i ] = 1;
		used++;

	}

}

int32_t stock::deflate_lengths_runs ( const uint8_t* lengths, int32_t amount, deflate_lengths_run* runs ) {

	int32_t made = 0;

	for ( int32_t at = 0; at < amount; ) {

		uint8_t value = lengths [ at ];
		int32_t same = 1;

		while ( at + same < amount && lengths [ at + same ] == value )
			same++;

		at += same;

		if ( value == 0 ) {

			while ( same >= 11 ) {

				int32_t taken = min ( same, 138 );

				runs [ made++ ] = { 18, static_cast < uint8_t > ( taken - 11 ) };
				same -= taken;

			}

			if ( same >= 3 ) {

				runs [ made++ ] = { 17, static_cast < uint8_t > ( same - 3 ) };
				same = 0;

			}

			while ( same-- > 0 )
				runs [ made++ ] = { 0, 0 };

			continue;

		}

		runs [ made++ ] = { value, 0 };
		same--;

		while ( same >= 3 ) {

			int32_t taken = min ( same, 6 );

			runs [ made++ ] = { 16, static_cast < uint8_t > ( taken - 3 ) };
			same -= taken;

		}

		while ( same-- > 0 )
			runs [ made++ ] = { value, 0 };

	}

	return made;

}

void stock::deflate_run::literal ( int32_t at ) {

	tokens.push ( { 0, data [ at ] } );
	block_end = at + 1;

	if ( tokens.count ( ) >= DEFLATE_BLOCK_TOKENS )
		flush ( false );

}

void stock::deflate_run::match ( int32_t at, int32_t length, int32_t distance ) {

	tokens.push ( { static_cast < uint16_t > ( length ), static_cast < uint16_t > ( distance ) } );
	block_end = at + length;

	if ( tokens.count ( ) >= DEFLATE_BLOCK_TOKENS )
		flush ( false );

}

void stock::deflate_run::write_stored ( bool last ) {

	int32_t at = block_start;

	do {

		int32_t piece = min ( block_end - at, DEFLATE_STORED_MOST );
		uint8_t head [ 4 ];

		bits.put ( last && at + piece == block_end ? 1 : 0, 1 );
		bits.put ( 0, 2 );
		bits.align ( );
		write_le16 ( head, static_cast < uint16_t > ( piece ) );
		write_le16 ( head + 2, static_cast < uint16_t > ( piece ^ 0xFFFF ) );
		bits.out->add ( head, 4 );
		bits.out->add ( data + at, piece );
		at += piece;

	} while ( at < block_end );

}

void stock::deflate_run::write_tokens ( const deflate_code& lengths, const deflate_code& distances ) {

	for ( const deflate_token& token : tokens ) {

		if ( token.length == 0 ) {

			bits.put ( lengths.codes [ token.value ], lengths.lengths [ token.value ] );

			continue;

		}

		int32_t symbol = deflate_table.length_symbol [ token.length ];
		int32_t distance = deflate_distance_symbol ( token.value );

		bits.put ( lengths.codes [ 257 + symbol ], lengths.lengths [ 257 + symbol ] );
		bits.put ( token.length - inflate_table.length_base [ symbol ], inflate_table.length_extra [ symbol ] );
		bits.put ( distances.codes [ distance ], distances.lengths [ distance ] );
		bits.put ( token.value - inflate_table.distance_base [ distance ], inflate_table.distance_extra [ distance ] );

	}

	bits.put ( lengths.codes [ DEFLATE_END_SYMBOL ], lengths.lengths [ DEFLATE_END_SYMBOL ] );

}

void stock::deflate_run::flush ( bool last ) {

	const uint8_t order_of [ DEFLATE_ORDER_SYMBOLS ] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
	int32_t length_counts [ DEFLATE_LENGTH_SYMBOLS ] = { };
	int32_t distance_counts [ DEFLATE_DISTANCE_SYMBOLS ] = { };
	int32_t order_counts [ DEFLATE_ORDER_SYMBOLS ] = { };
	uint8_t joined [ DEFLATE_LENGTH_SYMBOLS + DEFLATE_DISTANCE_SYMBOLS ];
	deflate_lengths_run runs [ DEFLATE_LENGTH_SYMBOLS + DEFLATE_DISTANCE_SYMBOLS ];
	deflate_code lengths;
	deflate_code distances;
	deflate_code order;
	deflate_code fixed_lengths;
	deflate_code fixed_distances;
	int64_t extra_bits = 0;

	if ( level == deflate_level::STORE ) {

		write_stored ( last );
		block_start = block_end;

		return;

	}

	for ( const deflate_token& token : tokens ) {

		if ( token.length == 0 ) {

			length_counts [ token.value ]++;

			continue;

		}

		int32_t symbol = deflate_table.length_symbol [ token.length ];
		int32_t distance = deflate_distance_symbol ( token.value );

		length_counts [ 257 + symbol ]++;
		distance_counts [ distance ]++;
		extra_bits += inflate_table.length_extra [ symbol ] + inflate_table.distance_extra [ distance ];

	}

	length_counts [ DEFLATE_END_SYMBOL ] = 1;
	lengths.build ( length_counts, DEFLATE_LENGTH_SYMBOLS, HUFFMAN_LENGTH_MOST );
	distances.build ( distance_counts, DEFLATE_DISTANCE_SYMBOLS, HUFFMAN_LENGTH_MOST );
	fixed_lengths.fixed_lengths ( );
	fixed_distances.fixed_distances ( );

	int32_t length_used = DEFLATE_LENGTH_SYMBOLS;
	int32_t distance_used = DEFLATE_DISTANCE_SYMBOLS;
	int32_t order_used = DEFLATE_ORDER_SYMBOLS;

	while ( length_used > 257 && lengths.lengths [ length_used - 1 ] == 0 )
		length_used--;

	while ( distance_used > 1 && distances.lengths [ distance_used - 1 ] == 0 )
		distance_used--;

	bytes_copy ( joined, lengths.lengths, length_used );
	bytes_copy ( joined + length_used, distances.lengths, distance_used );

	int32_t run_count = deflate_lengths_runs ( joined, length_used + distance_used, runs );

	for ( int32_t i = 0; i < run_count; i++ )
		order_counts [ runs [ i ].symbol ]++;

	order.build ( order_counts, DEFLATE_ORDER_SYMBOLS, 7 );

	while ( order_used > 4 && order.lengths [ order_of [ order_used - 1 ] ] == 0 )
		order_used--;

	int64_t dynamic_cost = 17 + 3 * order_used + extra_bits;
	int64_t fixed_cost = 3 + extra_bits;

	for ( int32_t i = 0; i < run_count; i++ )
		dynamic_cost += order.lengths [ runs [ i ].symbol ] + ( runs [ i ].symbol == 16 ? 2 : runs [ i ].symbol == 17 ? 3 : runs [ i ].symbol == 18 ? 7 : 0 );

	for ( int32_t i = 0; i < DEFLATE_LENGTH_SYMBOLS; i++ ) {

		dynamic_cost += static_cast < int64_t > ( length_counts [ i ] ) * lengths.lengths [ i ];
		fixed_cost += static_cast < int64_t > ( length_counts [ i ] ) * fixed_lengths.lengths [ i ];

	}

	for ( int32_t i = 0; i < DEFLATE_DISTANCE_SYMBOLS; i++ ) {

		dynamic_cost += static_cast < int64_t > ( distance_counts [ i ] ) * distances.lengths [ i ];
		fixed_cost += static_cast < int64_t > ( distance_counts [ i ] ) * fixed_distances.lengths [ i ];

	}

	int64_t stored_bytes = block_end - block_start;
	int64_t stored_cost = max ( ( stored_bytes + DEFLATE_STORED_MOST - 1 ) / DEFLATE_STORED_MOST, static_cast < int64_t > ( 1 ) ) * 42 + stored_bytes * 8;

	if ( stored_cost <= dynamic_cost && stored_cost <= fixed_cost ) {

		write_stored ( last );

	} else if ( fixed_cost <= dynamic_cost ) {

		bits.put ( last ? 1 : 0, 1 );
		bits.put ( 1, 2 );
		write_tokens ( fixed_lengths, fixed_distances );

	} else {

		bits.put ( last ? 1 : 0, 1 );
		bits.put ( 2, 2 );
		bits.put ( static_cast < uint32_t > ( length_used - 257 ), 5 );
		bits.put ( static_cast < uint32_t > ( distance_used - 1 ), 5 );
		bits.put ( static_cast < uint32_t > ( order_used - 4 ), 4 );

		for ( int32_t i = 0; i < order_used; i++ )
			bits.put ( order.lengths [ order_of [ i ] ], 3 );

		for ( int32_t i = 0; i < run_count; i++ ) {

			int32_t symbol = runs [ i ].symbol;

			bits.put ( order.codes [ symbol ], order.lengths [ symbol ] );

			if ( symbol >= 16 )
				bits.put ( runs [ i ].extra, symbol == 16 ? 2 : symbol == 17 ? 3 : 7 );

		}

		write_tokens ( lengths, distances );

	}

	tokens.clear ( );
	block_start = block_end;

}

void stock::deflate_run::store_all ( ) {

	block_end = size;

}

void stock::deflate_run::greedy ( ) {

	finder.begin ( data, size, DEFLATE_WINDOW, 4, DEFLATE_MATCH_MOST );

	for ( int32_t at = 0; at < size; ) {

		int32_t distance = 0;
		int32_t length = finder.find ( at, distance, 0, DEFLATE_FAST_DEPTH, DEFLATE_FAST_ENOUGH );

		if ( length == 0 ) {

			literal ( at++ );

			continue;

		}

		match ( at, length, distance );

		if ( length <= DEFLATE_FAST_ENOUGH )
			finder.place ( at + length );
		else
			finder.skip ( at + length );

		at += length;

	}

}

void stock::deflate_run::lazy ( ) {

	int32_t held_length = 0;
	int32_t held_distance = 0;

	finder.begin ( data, size, DEFLATE_WINDOW, 3, DEFLATE_MATCH_MOST );

	for ( int32_t at = 0; at < size; ) {

		int32_t distance = 0;
		int32_t length = finder.find ( at, distance, held_length, DEFLATE_THOROUGH_DEPTH, DEFLATE_MATCH_MOST );

		if ( held_length > 0 && length == 0 ) {

			match ( at - 1, held_length, held_distance );
			finder.place ( at - 1 + held_length );
			at += held_length - 1;
			held_length = 0;

			continue;

		}

		if ( held_length > 0 )
			literal ( at - 1 );

		if ( length == 0 ) {

			literal ( at++ );

			continue;

		}

		held_length = length;
		held_distance = distance;
		at++;

	}

	if ( held_length > 0 )
		match ( size - 1, held_length, held_distance );

}

bool stock::deflate_append ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level ) {

	if ( size < 0 || size > DEFLATE_IN_MOST )
		return false;

	deflate_run run;

	run.data = static_cast < const uint8_t* > ( from );
	run.size = static_cast < int32_t > ( size );
	run.level = level;
	run.bits.out = &out;
	run.tokens.reserve ( DEFLATE_BLOCK_TOKENS );
	out.reserve ( out.count ( ) + static_cast < int32_t > ( size / 2 ) + 64 );

	if ( level == deflate_level::STORE || size == 0 )
		run.store_all ( );
	else if ( level == deflate_level::FAST )
		run.greedy ( );
	else
		run.lazy ( );

	run.flush ( true );
	run.bits.align ( );

	return true;

}

bool stock::deflate ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level ) {

	out.clear ( );

	return deflate_append ( from, size, out, level );

}

bool stock::deflate_zlib ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level ) {

	uint32_t flags = static_cast < uint32_t > ( level == deflate_level::STORE ? 0 : level == deflate_level::FAST ? 1 : 3 ) << 6;
	uint8_t tail [ 4 ];

	flags += 31 - ( 0x7800u + flags ) % 31;
	out.clear ( );
	out.push ( 0x78 );
	out.push ( static_cast < uint8_t > ( flags ) );

	if ( !deflate_append ( from, size, out, level ) ) {

		out.clear ( );

		return false;

	}

	write_be32 ( tail, adler32 ( from, size ) );
	out.add ( tail, 4 );

	return true;

}

bool stock::deflate_gzip ( const void* from, int64_t size, list < uint8_t >& out, deflate_level level ) {

	uint8_t head [ 10 ] = { 0x1F, 0x8B, 8, 0, 0, 0, 0, 0, static_cast < uint8_t > ( level == deflate_level::THOROUGH ? 2 : level == deflate_level::FAST ? 4 : 0 ), 255 };
	uint8_t tail [ 8 ];

	out.clear ( );
	out.add ( head, 10 );

	if ( !deflate_append ( from, size, out, level ) ) {

		out.clear ( );

		return false;

	}

	write_le32 ( tail, crc32 ( from, size ) );
	write_le32 ( tail + 4, static_cast < uint32_t > ( size ) );
	out.add ( tail, 8 );

	return true;

}