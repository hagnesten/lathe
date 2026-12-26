#include "sound/formats/vorbis/setup/setup.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool sound::setup_identity ( const uint8_t* bytes, int64_t size, vorbis_setup& out, stock::text& why ) {

	vorbis_bits from = vorbis_bits_over ( bytes, size );

	if ( vorbis_read ( from, 8 ) != 1 || !vorbis_word ( from, "vorbis", 6 ) ) {

		why = stock::text ( "the first packet is not a Vorbis identification header" );

		return false;

	}

	uint32_t version = vorbis_read ( from, 32 );

	out.channels = static_cast < int32_t > ( vorbis_read ( from, 8 ) );
	out.sample_rate = static_cast < int32_t > ( vorbis_read ( from, 32 ) );
	vorbis_read ( from, 32 );
	vorbis_read ( from, 32 );
	vorbis_read ( from, 32 );
	out.blocks [ 0 ] = 1 << vorbis_read ( from, 4 );
	out.blocks [ 1 ] = 1 << vorbis_read ( from, 4 );

	bool framed = vorbis_read ( from, 1 ) == 1;

	if ( version != 0 || out.channels <= 0 || out.sample_rate <= 0 || out.blocks [ 0 ] < SETUP_BLOCK_LEAST || out.blocks [ 1 ] > SETUP_BLOCK_MOST || out.blocks [ 0 ] > out.blocks [ 1 ] || !framed || from.ended ) {

		why = stock::text ( "the Vorbis identification header is damaged or names a version, channel count, rate or block size Vorbis I does not allow" );

		return false;

	}

	return true;

}

bool sound::setup_comment ( const uint8_t* bytes, int32_t size, const char* name, int64_t& out ) {

	stock::text words ( reinterpret_cast < const char* > ( bytes ), size );
	int32_t named = words.find ( "=" );

	return named > 0 && stock::equal_folded ( stock::text ( words.get ( ), named ).get ( ), name ) && stock::scan_number ( words.get ( ) + named + 1, size - named - 1, out ).fine && out >= 0;

}

bool sound::setup_comments ( const uint8_t* bytes, int64_t size, vorbis_setup& out, stock::text& why ) {

	vorbis_bits from = vorbis_bits_over ( bytes, size );

	if ( vorbis_read ( from, 8 ) != 3 || !vorbis_word ( from, "vorbis", 6 ) ) {

		why = stock::text ( "the second packet is not a Vorbis comment header" );

		return false;

	}

	setup_loops ( bytes, size, 7, out );

	return true;

}

void sound::setup_loops ( const uint8_t* bytes, int64_t size, int64_t at, vorbis_setup& out ) {

	int64_t length = 0;

	if ( at + 4 > size )
		return;

	at += 4 + static_cast < int64_t > ( stock::read_le32 ( bytes + at ) ) + 4;

	for ( ; at + 4 <= size; at += stock::read_le32 ( bytes + at ) + 4ll ) {

		int64_t room = size - at - 4;
		int32_t held = static_cast < int32_t > ( stock::min < int64_t > ( stock::read_le32 ( bytes + at ), SETUP_COMMENT_MOST ) );

		if ( held > room || held == SETUP_COMMENT_MOST )
			continue;

		setup_comment ( bytes + at + 4, held, "LOOPSTART", out.loop_start );
		setup_comment ( bytes + at + 4, held, "LOOPEND", out.loop_end );
		setup_comment ( bytes + at + 4, held, "LOOPLENGTH", length );

	}

	if ( length > 0 )
		out.loop_end = out.loop_start + length;

}

void sound::setup_floor_order ( vorbis_floor& floor ) {

	int32_t count = floor.xs.count ( );

	floor.order_by_x.resize ( count );
	floor.low_neighbors.resize ( count );
	floor.high_neighbors.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		floor.order_by_x [ i ] = i;

	for ( int32_t i = 1; i < count; i++ ) {

		int32_t moving = floor.order_by_x [ i ];
		int32_t j = i;

		while ( j > 0 && floor.xs [ floor.order_by_x [ j - 1 ] ] > floor.xs [ moving ] ) {

			floor.order_by_x [ j ] = floor.order_by_x [ j - 1 ];
			j--;

		}

		floor.order_by_x [ j ] = moving;

	}

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t low = -1;
		int32_t high = -1;

		for ( int32_t j = 0; j < i; j++ ) {

			if ( floor.xs [ j ] < floor.xs [ i ] && ( low < 0 || floor.xs [ j ] > floor.xs [ low ] ) )
				low = j;

			if ( floor.xs [ j ] > floor.xs [ i ] && ( high < 0 || floor.xs [ j ] < floor.xs [ high ] ) )
				high = j;

		}

		floor.low_neighbors [ i ] = low;
		floor.high_neighbors [ i ] = high;

	}

}

bool sound::setup_floor ( vorbis_bits& from, const vorbis_setup& setup, vorbis_floor& out, stock::text& why ) {

	int32_t books = setup.books.count ( );

	out = vorbis_floor ( );
	out.type = static_cast < int32_t > ( vorbis_read ( from, 16 ) );

	if ( out.type == 0 ) {

		out.order = static_cast < int32_t > ( vorbis_read ( from, 8 ) );
		out.rate = static_cast < int32_t > ( vorbis_read ( from, 16 ) );
		out.bark_size = static_cast < int32_t > ( vorbis_read ( from, 16 ) );
		out.amplitude_bits = static_cast < int32_t > ( vorbis_read ( from, 6 ) );
		out.amplitude_offset = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

		int32_t count = static_cast < int32_t > ( vorbis_read ( from, 4 ) ) + 1;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t book = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

			if ( book >= books ) {

				why = stock::text ( "a floor names a codebook that is not there" );

				return false;

			}

			out.books.push ( book );

		}

		if ( out.order < 1 || out.rate < 1 || out.bark_size < 1 || out.amplitude_bits < 1 ) {

			why = stock::text ( "a type 0 floor has no order, rate, bark map or amplitude" );

			return false;

		}

		return !from.ended;

	}

	if ( out.type != 1 ) {

		why = stock::text ( "a floor has a type Vorbis I does not define" );

		return false;

	}

	int32_t partitions = static_cast < int32_t > ( vorbis_read ( from, 5 ) );
	int32_t classes = -1;

	for ( int32_t i = 0; i < partitions; i++ ) {

		int32_t one = static_cast < int32_t > ( vorbis_read ( from, 4 ) );

		out.partition_classes.push ( one );
		classes = one > classes ? one : classes;

	}

	for ( int32_t c = 0; c <= classes; c++ ) {

		out.class_dimensions [ c ] = static_cast < int32_t > ( vorbis_read ( from, 3 ) ) + 1;
		out.class_subclasses [ c ] = static_cast < int32_t > ( vorbis_read ( from, 2 ) );

		if ( out.class_subclasses [ c ] > 0 ) {

			out.class_masters [ c ] = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

			if ( out.class_masters [ c ] >= books ) {

				why = stock::text ( "a floor names a codebook that is not there" );

				return false;

			}

		}

		for ( int32_t j = 0; j < ( 1 << out.class_subclasses [ c ] ); j++ ) {

			out.subclass_books [ c ] [ j ] = static_cast < int32_t > ( vorbis_read ( from, 8 ) ) - 1;

			if ( out.subclass_books [ c ] [ j ] >= books ) {

				why = stock::text ( "a floor names a codebook that is not there" );

				return false;

			}

		}

	}

	out.multiplier = static_cast < int32_t > ( vorbis_read ( from, 2 ) ) + 1;

	int32_t range_bits = static_cast < int32_t > ( vorbis_read ( from, 4 ) );

	out.xs.push ( 0 );
	out.xs.push ( 1 << range_bits );

	for ( int32_t i = 0; i < partitions; i++ ) {

		int32_t c = out.partition_classes [ i ];

		for ( int32_t j = 0; j < out.class_dimensions [ c ]; j++ ) {

			if ( out.xs.count ( ) >= SETUP_FLOOR1_VALUES_MOST ) {

				why = stock::text ( "a floor has more than 65 points" );

				return false;

			}

			out.xs.push ( static_cast < int32_t > ( vorbis_read ( from, range_bits ) ) );

		}

	}

	for ( int32_t i = 0; i < out.xs.count ( ); i++ ) {

		for ( int32_t j = 0; j < i; j++ ) {

			if ( out.xs [ i ] == out.xs [ j ] ) {

				why = stock::text ( "a floor has two points at the same place" );

				return false;

			}

		}

	}

	setup_floor_order ( out );

	return !from.ended;

}

bool sound::setup_residue ( vorbis_bits& from, const vorbis_setup& setup, vorbis_residue& out, stock::text& why ) {

	int32_t books = setup.books.count ( );

	out = vorbis_residue ( );
	out.type = static_cast < int32_t > ( vorbis_read ( from, 16 ) );

	if ( out.type > 2 ) {

		why = stock::text ( "a residue has a type Vorbis I does not define" );

		return false;

	}

	out.begin = static_cast < int32_t > ( vorbis_read ( from, 24 ) );
	out.end = static_cast < int32_t > ( vorbis_read ( from, 24 ) );
	out.partition_size = static_cast < int32_t > ( vorbis_read ( from, 24 ) ) + 1;
	out.classifications = static_cast < int32_t > ( vorbis_read ( from, 6 ) ) + 1;
	out.classbook = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

	if ( out.classbook >= books || out.end < out.begin ) {

		why = stock::text ( "a residue names a codebook that is not there, or ends before it begins" );

		return false;

	}

	stock::list < int32_t > cascades;

	for ( int32_t i = 0; i < out.classifications; i++ ) {

		int32_t low = static_cast < int32_t > ( vorbis_read ( from, 3 ) );
		int32_t high = vorbis_read ( from, 1 ) ? static_cast < int32_t > ( vorbis_read ( from, 5 ) ) : 0;

		cascades.push ( high * 8 + low );

	}

	out.books.resize ( out.classifications * 8 );

	for ( int32_t i = 0; i < out.classifications; i++ ) {

		for ( int32_t pass = 0; pass < 8; pass++ ) {

			int32_t book = -1;

			if ( cascades [ i ] & ( 1 << pass ) ) {

				book = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

				if ( book >= books || setup.books [ book ].vectors.empty ( ) ) {

					why = stock::text ( "a residue names a codebook that is not there or has no vectors" );

					return false;

				}

			}

			out.books [ i * 8 + pass ] = book;

		}

	}

	return !from.ended;

}

bool sound::setup_mapping ( vorbis_bits& from, const vorbis_setup& setup, vorbis_mapping& out, stock::text& why ) {

	out = vorbis_mapping ( );

	if ( vorbis_read ( from, 16 ) != 0 ) {

		why = stock::text ( "a mapping has a type Vorbis I does not define" );

		return false;

	}

	out.submaps = vorbis_read ( from, 1 ) ? static_cast < int32_t > ( vorbis_read ( from, 4 ) ) + 1 : 1;

	if ( vorbis_read ( from, 1 ) ) {

		int32_t steps = static_cast < int32_t > ( vorbis_read ( from, 8 ) ) + 1;
		int32_t bits = vorbis_ilog ( static_cast < uint32_t > ( setup.channels - 1 ) );

		for ( int32_t i = 0; i < steps; i++ ) {

			int32_t magnitude = static_cast < int32_t > ( vorbis_read ( from, bits ) );
			int32_t angle = static_cast < int32_t > ( vorbis_read ( from, bits ) );

			if ( magnitude == angle || magnitude >= setup.channels || angle >= setup.channels ) {

				why = stock::text ( "a mapping couples a channel with itself or one that is not there" );

				return false;

			}

			out.magnitudes.push ( magnitude );
			out.angles.push ( angle );

		}

	}

	if ( vorbis_read ( from, 2 ) != 0 ) {

		why = stock::text ( "a mapping's reserved bits are not zero" );

		return false;

	}

	out.mux.resize ( setup.channels );

	for ( int32_t c = 0; c < setup.channels; c++ ) {

		out.mux [ c ] = out.submaps > 1 ? static_cast < int32_t > ( vorbis_read ( from, 4 ) ) : 0;

		if ( out.mux [ c ] >= out.submaps ) {

			why = stock::text ( "a mapping sends a channel to a submap that is not there" );

			return false;

		}

	}

	for ( int32_t s = 0; s < out.submaps; s++ ) {

		vorbis_read ( from, 8 );
		out.floors [ s ] = static_cast < int32_t > ( vorbis_read ( from, 8 ) );
		out.residues [ s ] = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

		if ( out.floors [ s ] >= setup.floors.count ( ) || out.residues [ s ] >= setup.residues.count ( ) ) {

			why = stock::text ( "a mapping names a floor or residue that is not there" );

			return false;

		}

	}

	return !from.ended;

}

bool sound::setup_read ( const uint8_t* bytes, int64_t size, vorbis_setup& out, stock::text& why ) {

	vorbis_bits from = vorbis_bits_over ( bytes, size );

	if ( vorbis_read ( from, 8 ) != 5 || !vorbis_word ( from, "vorbis", 6 ) ) {

		why = stock::text ( "the third packet is not a Vorbis setup header" );

		return false;

	}

	int32_t count = static_cast < int32_t > ( vorbis_read ( from, 8 ) ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {

		vorbis_book book;

		if ( !books_read ( from, book, why ) )
			return false;

		out.books.push ( stock::move ( book ) );

	}

	count = static_cast < int32_t > ( vorbis_read ( from, 6 ) ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( vorbis_read ( from, 16 ) != 0 ) {

			why = stock::text ( "the setup has a time value that is not zero" );

			return false;

		}

	}

	count = static_cast < int32_t > ( vorbis_read ( from, 6 ) ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {

		vorbis_floor floor;

		if ( !setup_floor ( from, out, floor, why ) ) {

			if ( why.empty ( ) )
				why = stock::text ( "the setup ends inside a floor" );

			return false;

		}

		out.floors.push ( stock::move ( floor ) );

	}

	count = static_cast < int32_t > ( vorbis_read ( from, 6 ) ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {

		vorbis_residue residue;

		if ( !setup_residue ( from, out, residue, why ) ) {

			if ( why.empty ( ) )
				why = stock::text ( "the setup ends inside a residue" );

			return false;

		}

		out.residues.push ( stock::move ( residue ) );

	}

	count = static_cast < int32_t > ( vorbis_read ( from, 6 ) ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {

		vorbis_mapping mapping;

		if ( !setup_mapping ( from, out, mapping, why ) ) {

			if ( why.empty ( ) )
				why = stock::text ( "the setup ends inside a mapping" );

			return false;

		}

		out.mappings.push ( stock::move ( mapping ) );

	}

	count = static_cast < int32_t > ( vorbis_read ( from, 6 ) ) + 1;

	for ( int32_t i = 0; i < count; i++ ) {

		vorbis_mode mode;

		mode.long_block = vorbis_read ( from, 1 ) != 0;

		uint32_t window = vorbis_read ( from, 16 );
		uint32_t transform = vorbis_read ( from, 16 );

		mode.mapping = static_cast < int32_t > ( vorbis_read ( from, 8 ) );

		if ( window != 0 || transform != 0 || mode.mapping >= out.mappings.count ( ) ) {

			why = stock::text ( "a mode names a window, transform or mapping Vorbis I does not define" );

			return false;

		}

		out.modes.push ( mode );

	}

	if ( vorbis_read ( from, 1 ) != 1 || from.ended ) {

		why = stock::text ( "the setup header is cut short or not framed" );

		return false;

	}

	return true;

}

int32_t sound::setup_channel ( int32_t channels, int32_t index ) {

	const int8_t orders [ 9 ] [ 8 ] = { { }, { 0 }, { 0, 1 }, { 0, 2, 1 }, { 0, 1, 2, 3 }, { 0, 2, 1, 3, 4 }, { 0, 2, 1, 4, 5, 3 }, { 0, 2, 1, 5, 6, 4, 3 }, { 0, 2, 1, 6, 7, 4, 5, 3 } };

	return channels > 8 ? index : orders [ channels ] [ index ];

}

void sound::setup_pairs ( int32_t channels, vorbis_mapping& mapping ) {

	int32_t sides = channels == 2 || channels == 4 ? 0 : 1;

	if ( channels < 2 || channels > 8 )
		return;

	mapping.magnitudes.push ( 0 );
	mapping.angles.push ( 1 + sides );

	for ( int32_t c = 2 + sides; c + 1 < channels; c += 2 ) {

		mapping.magnitudes.push ( c );
		mapping.angles.push ( c + 1 );

	}

}