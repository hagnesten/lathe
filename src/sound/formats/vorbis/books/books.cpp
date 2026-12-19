#include "sound/formats/vorbis/books/books.h"
#include "stock/strings/writer/writer.h"

int32_t sound::books_lookup1 ( int32_t entries, int32_t dimensions ) {

	if ( entries <= 0 || dimensions <= 0 )
		return 0;

	int32_t r = 1;

	while ( true ) {

		int64_t power = 1;
		bool over = false;

		for ( int32_t d = 0; d < dimensions && !over; d++ ) {

			power *= r + 1;
			over = power > entries;

		}

		if ( over )
			return r;

		r++;

	}

}

bool sound::books_words ( vorbis_book& book, stock::text& why ) {

	uint32_t marker [ BOOKS_LENGTH_MOST + 1 ] = { };

	book.words.resize ( book.entries );

	for ( int32_t i = 0; i < book.entries; i++ ) {

		int32_t length = book.lengths [ i ];

		book.words [ i ] = 0;

		if ( length == 0 )
			continue;

		uint32_t entry = marker [ length ];

		if ( length < 32 && ( entry >> length ) != 0 ) {

			why = stock::text ( "a codebook has more codes than its lengths allow" );

			return false;

		}

		book.words [ i ] = entry;

		for ( int32_t j = length; j > 0; j-- ) {

			if ( marker [ j ] & 1u ) {

				marker [ j ] = j == 1 ? marker [ 1 ] + 1u : marker [ j - 1 ] << 1;

				break;

			}

			marker [ j ]++;

		}

		for ( int32_t j = length + 1; j <= BOOKS_LENGTH_MOST; j++ ) {

			if ( ( marker [ j ] >> 1 ) != entry )
				break;

			entry = marker [ j ];
			marker [ j ] = marker [ j - 1 ] << 1;

		}

	}

	return true;

}

bool sound::books_tree ( vorbis_book& book, stock::text& why ) {

	book.tree.clear ( );
	book.tree.push ( 0 );
	book.tree.push ( 0 );

	for ( int32_t i = 0; i < book.entries; i++ ) {

		int32_t length = book.lengths [ i ];
		int32_t node = 0;

		if ( length == 0 )
			continue;

		for ( int32_t b = length - 1; b >= 0; b-- ) {

			int32_t way = static_cast < int32_t > ( ( book.words [ i ] >> b ) & 1u );
			int32_t slot = node * 2 + way;

			if ( book.tree [ slot ] < 0 ) {

				why = stock::text ( "a codebook has a code that starts another" );

				return false;

			}

			if ( b == 0 ) {

				if ( book.tree [ slot ] != 0 ) {

					why = stock::text ( "a codebook has a code that starts another" );

					return false;

				}

				book.tree [ slot ] = -( i + 1 );

				break;

			}

			if ( book.tree [ slot ] == 0 ) {

				book.tree [ slot ] = book.tree.count ( ) / 2;
				book.tree.push ( 0 );
				book.tree.push ( 0 );

			}

			node = book.tree [ slot ];

		}

	}

	return true;

}

bool sound::books_read ( vorbis_bits& from, vorbis_book& out, stock::text& why ) {

	out = vorbis_book ( );

	if ( vorbis_read ( from, 24 ) != BOOKS_SYNC ) {

		why = stock::text ( "a codebook does not start with its sync word" );

		return false;

	}

	out.dimensions = static_cast < int32_t > ( vorbis_read ( from, 16 ) );
	out.entries = static_cast < int32_t > ( vorbis_read ( from, 24 ) );

	if ( out.dimensions <= 0 || out.entries <= 0 || out.entries > BOOKS_ENTRIES_MOST ) {

		why = stock::text ( "a codebook has no dimensions or entries, or too many" );

		return false;

	}

	out.lengths.resize ( out.entries );

	if ( vorbis_read ( from, 1 ) ) {

		int32_t current = 0;
		int32_t length = static_cast < int32_t > ( vorbis_read ( from, 5 ) ) + 1;

		while ( current < out.entries && !from.ended ) {

			int32_t number = static_cast < int32_t > ( vorbis_read ( from, vorbis_ilog ( static_cast < uint32_t > ( out.entries - current ) ) ) );

			if ( current + number > out.entries || length > BOOKS_LENGTH_MOST ) {

				why = stock::text ( "a codebook's ordered lengths run past its entries" );

				return false;

			}

			for ( int32_t i = 0; i < number; i++ )
				out.lengths [ current + i ] = static_cast < uint8_t > ( length );

			current += number;
			length++;

		}

	} else {

		bool sparse = vorbis_read ( from, 1 ) != 0;

		for ( int32_t i = 0; i < out.entries; i++ ) {

			bool present = !sparse || vorbis_read ( from, 1 ) != 0;

			out.lengths [ i ] = present ? static_cast < uint8_t > ( vorbis_read ( from, 5 ) + 1 ) : 0;

		}

	}

	for ( uint8_t one : out.lengths )
		out.used += one > 0 ? 1 : 0;

	out.lookup = static_cast < int32_t > ( vorbis_read ( from, 4 ) );

	if ( out.lookup > 2 ) {

		why = stock::text ( "a codebook has a lookup type Vorbis does not define" );

		return false;

	}

	if ( out.lookup > 0 ) {

		float least = vorbis_float ( vorbis_read ( from, 32 ) );
		float step = vorbis_float ( vorbis_read ( from, 32 ) );
		int32_t value_bits = static_cast < int32_t > ( vorbis_read ( from, 4 ) ) + 1;
		bool sequence = vorbis_read ( from, 1 ) != 0;
		int64_t values = out.lookup == 1 ? books_lookup1 ( out.entries, out.dimensions ) : static_cast < int64_t > ( out.entries ) * out.dimensions;
		stock::list < uint32_t > multiplicands;

		if ( values <= 0 || values > BOOKS_VALUES_MOST || static_cast < int64_t > ( out.entries ) * out.dimensions > BOOKS_VALUES_MOST ) {

			why = stock::text ( "a codebook's lookup table is too big" );

			return false;

		}

		multiplicands.resize ( static_cast < int32_t > ( values ) );

		for ( int32_t i = 0; i < multiplicands.count ( ) && !from.ended; i++ )
			multiplicands [ i ] = vorbis_read ( from, value_bits );

		out.vectors.resize ( out.entries * out.dimensions );

		for ( int32_t e = 0; e < out.entries; e++ ) {

			float last = 0.0f;
			int64_t divisor = 1;

			for ( int32_t d = 0; d < out.dimensions; d++ ) {

				int64_t offset = out.lookup == 1 ? ( e / divisor ) % values : static_cast < int64_t > ( e ) * out.dimensions + d;
				float value = static_cast < float > ( multiplicands [ static_cast < int32_t > ( offset ) ] ) * step + least + last;

				out.vectors [ e * out.dimensions + d ] = value;

				if ( sequence )
					last = value;

				if ( out.lookup == 1 && divisor <= out.entries )
					divisor *= values;

			}

		}

	}

	if ( from.ended ) {

		why = stock::text ( "the setup ends inside a codebook" );

		return false;

	}

	return books_words ( out, why ) && books_tree ( out, why );

}

int32_t sound::books_decode ( const vorbis_book& book, vorbis_bits& from ) {

	int32_t node = 0;

	if ( book.tree.count ( ) < 2 || book.used == 0 )
		return -1;

	if ( book.used == 1 ) {

		for ( int32_t i = 0; i < book.entries; i++ ) {

			if ( book.lengths [ i ] == 0 )
				continue;

			vorbis_read ( from, book.lengths [ i ] );

			return from.ended ? -1 : i;

		}

	}

	for ( int32_t steps = 0; steps < BOOKS_LENGTH_MOST; steps++ ) {

		int32_t way = vorbis_bit ( from );

		if ( from.ended )
			return -1;

		int32_t next = book.tree [ node * 2 + way ];

		if ( next < 0 )
			return -next - 1;

		if ( next == 0 )
			return -1;

		node = next;

	}

	return -1;

}

const float* sound::books_vector ( const vorbis_book& book, int32_t entry ) {

	if ( book.vectors.empty ( ) || entry < 0 || entry >= book.entries )
		return nullptr;

	return book.vectors.data ( ) + entry * book.dimensions;

}