#include "sound/formats/vorbis/sink/sink.h"
#include "stock/essentials/basics/basics.h"

void sound::sink_put ( vorbis_sink& to, uint32_t value, int32_t count ) {

	for ( int32_t left = count; left > 0; ) {

		if ( to.bit == 0 )
			to.bytes.push ( 0 );

		int32_t take = 8 - to.bit < left ? 8 - to.bit : left;

		to.bytes.back ( ) = static_cast < uint8_t > ( to.bytes.back ( ) | ( value & ( ( 1u << take ) - 1 ) ) << to.bit );
		value >>= take;
		left -= take;
		to.bit = ( to.bit + take ) & 7;

	}

}

void sound::sink_word ( vorbis_sink& to, const char* letters, int32_t count ) {

	for ( int32_t i = 0; i < count; i++ )
		sink_put ( to, static_cast < uint8_t > ( letters [ i ] ), 8 );

}

uint32_t sound::sink_float ( int32_t whole ) {

	return whole < 0 ? 0x80000000u | 788u << 21 | static_cast < uint32_t > ( -whole ) : 788u << 21 | static_cast < uint32_t > ( whole );

}

void sound::sink_symbol ( vorbis_sink& to, const vorbis_book& book, int32_t entry ) {

	for ( int32_t b = book.lengths [ entry ] - 1; b >= 0; b-- )
		sink_put ( to, book.words [ entry ] >> b & 1u, 1 );

}

void sound::sink_sift ( stock::list < int32_t >& heap, const stock::list < vorbis_branch >& tree, int32_t at ) {

	while ( true ) {

		int32_t least = at;

		for ( int32_t child = at * 2 + 1; child <= at * 2 + 2 && child < heap.count ( ); child++ )
			if ( tree [ heap [ child ] ].weight < tree [ heap [ least ] ].weight )
				least = child;

		if ( least == at )
			return;

		stock::swap ( heap [ at ], heap [ least ] );
		at = least;

	}

}

int32_t sound::sink_least ( stock::list < int32_t >& heap, const stock::list < vorbis_branch >& tree ) {

	int32_t least = heap [ 0 ];

	heap [ 0 ] = heap.back ( );
	heap.pop ( );
	sink_sift ( heap, tree, 0 );

	return least;

}

int32_t sound::sink_lengths ( vorbis_book& book, const stock::list < uint32_t >& counts, int32_t flatten ) {

	stock::list < vorbis_branch > tree;
	stock::list < int32_t > heap;
	stock::list < int32_t > depths;
	int32_t longest = 0;

	for ( int32_t i = 0; i < counts.count ( ); i++ ) {

		if ( counts [ i ] == 0 )
			continue;

		vorbis_branch leaf;

		leaf.weight = ( counts [ i ] >> flatten ) + 1;
		leaf.entry = i;
		heap.push ( tree.count ( ) );
		tree.push ( leaf );

	}

	for ( int32_t i = heap.count ( ) / 2 - 1; i >= 0; i-- )
		sink_sift ( heap, tree, i );

	while ( heap.count ( ) > 1 ) {

		vorbis_branch joined;

		joined.left = sink_least ( heap, tree );
		joined.right = heap [ 0 ];
		joined.weight = tree [ joined.left ].weight + tree [ joined.right ].weight;
		heap [ 0 ] = tree.count ( );
		tree.push ( joined );
		sink_sift ( heap, tree, 0 );

	}

	depths.resize ( tree.count ( ) );
	depths.back ( ) = tree.count ( ) == 1 ? 1 : 0;

	for ( int32_t i = tree.count ( ) - 1; i >= 0; i-- ) {

		if ( tree [ i ].entry >= 0 ) {

			book.lengths [ tree [ i ].entry ] = static_cast < uint8_t > ( depths [ i ] < 255 ? depths [ i ] : 255 );
			longest = depths [ i ] > longest ? depths [ i ] : longest;

			continue;

		}

		depths [ tree [ i ].left ] = depths [ i ] + 1;
		depths [ tree [ i ].right ] = depths [ i ] + 1;

	}

	return longest;

}

void sound::sink_shape ( vorbis_book& book, const stock::list < uint32_t >& counts ) {

	stock::text why;
	int32_t flatten = 0;

	book.entries = counts.count ( );
	book.lengths.clear ( );
	book.lengths.resize ( book.entries );
	book.used = 0;

	for ( uint32_t one : counts )
		book.used += one > 0 ? 1 : 0;

	if ( book.used == 0 ) {

		book.used = 1;
		book.lengths [ 0 ] = 1;

	} else {

		while ( sink_lengths ( book, counts, flatten ) > SINK_SHAPE_LONGEST )
			flatten++;

	}

	books_words ( book, why );

}

void sound::sink_book ( vorbis_sink& to, const vorbis_book& book, int32_t most, int32_t step ) {

	bool sparse = book.used < book.entries;

	sink_put ( to, BOOKS_SYNC, 24 );
	sink_put ( to, static_cast < uint32_t > ( book.dimensions ), 16 );
	sink_put ( to, static_cast < uint32_t > ( book.entries ), 24 );
	sink_put ( to, 0, 1 );
	sink_put ( to, sparse ? 1 : 0, 1 );

	for ( uint8_t length : book.lengths ) {

		if ( sparse )
			sink_put ( to, length > 0 ? 1 : 0, 1 );

		if ( length > 0 )
			sink_put ( to, length - 1u, 5 );

	}

	sink_put ( to, most > 0 ? 1 : 0, 4 );

	if ( most == 0 )
		return;

	int32_t bits = vorbis_ilog ( static_cast < uint32_t > ( most * 2 ) );

	sink_put ( to, sink_float ( -most * step ), 32 );
	sink_put ( to, sink_float ( step ), 32 );
	sink_put ( to, static_cast < uint32_t > ( bits - 1 ), 4 );
	sink_put ( to, 0, 1 );

	for ( int32_t i = 0; i <= most * 2; i++ )
		sink_put ( to, static_cast < uint32_t > ( i ), bits );

}