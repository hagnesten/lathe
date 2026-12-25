#include "tests/hdf_tests/hdf_tests.h"
#include "tests/alembic_tests/alembic_tests.h"
#include "models/alembic/reading/reading.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

uint64_t tests::hdf_here ( hdf_out& to ) {

	while ( to.bytes.count ( ) % 8 )
		to.bytes.push ( 0 );

	return static_cast < uint64_t > ( to.bytes.count ( ) );

}

void tests::hdf_letters ( stock::list < uint8_t >& to, const char* letters ) {

	to.add ( reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ) );

}

void tests::hdf_type_put ( stock::list < uint8_t >& to, stock::hdf_kind kind, int32_t size ) {

	to.push ( kind == stock::hdf_kind::WHOLE ? 0x10 : kind == stock::hdf_kind::REAL ? 0x11 : 0x13 );
	abc_natural ( to, 0, 3 );
	abc_natural ( to, static_cast < uint64_t > ( size ), 4 );

	if ( kind != stock::hdf_kind::WORDS )
		abc_natural ( to, static_cast < uint64_t > ( size * 8 ) << 16, 4 );

	if ( kind == stock::hdf_kind::REAL )
		abc_natural ( to, 0, 8 );

}

void tests::hdf_space_put ( stock::list < uint8_t >& to, int64_t count, bool scalar, bool newer ) {

	to.push ( newer ? 2 : 1 );
	to.push ( scalar ? 0 : 1 );
	to.push ( 0 );
	to.push ( newer && !scalar ? 1 : 0 );

	if ( !newer )
		abc_natural ( to, 0, 4 );

	if ( !scalar )
		abc_natural ( to, static_cast < uint64_t > ( count ), 8 );

}

tests::hdf_note tests::hdf_value_note ( const stock::text& name, stock::hdf_kind kind, int32_t size, const void* from, int64_t count, bool scalar, hdf_style style ) {

	hdf_note made;
	stock::list < uint8_t > parts [ 3 ];

	hdf_letters ( parts [ 0 ], name.get ( ) );
	parts [ 0 ].push ( 0 );
	hdf_type_put ( parts [ 1 ], kind, size );
	hdf_space_put ( parts [ 2 ], count, scalar, style == hdf_style::NEW );
	made.kind = 12;
	made.bytes.push ( style == hdf_style::OLD ? 1 : style == hdf_style::NEW ? 3 : 2 );
	made.bytes.push ( 0 );

	for ( const stock::list < uint8_t >& part : parts )
		abc_natural ( made.bytes, static_cast < uint64_t > ( part.count ( ) ), 2 );

	if ( style == hdf_style::NEW )
		made.bytes.push ( 0 );

	for ( const stock::list < uint8_t >& part : parts ) {

		made.bytes.add ( part.data ( ), part.count ( ) );

		for ( int32_t i = part.count ( ); style == hdf_style::OLD && i % 8; i++ )
			made.bytes.push ( 0 );

	}

	made.bytes.add ( static_cast < const uint8_t* > ( from ), static_cast < int32_t > ( count * size ) );

	return made;

}

tests::hdf_note tests::hdf_facts_note ( const stock::text& name, const stock::list < uint32_t >& facts, hdf_style style ) {

	return hdf_value_note ( name, stock::hdf_kind::WHOLE, 4, facts.data ( ), facts.count ( ), false, style );

}

void tests::hdf_link_put ( stock::list < uint8_t >& to, const hdf_entry& link, int64_t order ) {

	to.push ( 1 );
	to.push ( 5 );
	abc_natural ( to, static_cast < uint64_t > ( order ), 8 );
	abc_natural ( to, static_cast < uint64_t > ( link.name.size ( ) ), 2 );
	hdf_letters ( to, link.name.get ( ) );
	abc_natural ( to, link.at, 8 );

}

void tests::hdf_notes_put ( stock::list < uint8_t >& to, const stock::list < hdf_note >& notes, int32_t first, int32_t end, bool newer ) {

	for ( int32_t i = first; i < end; i++ ) {

		int32_t size = notes [ i ].bytes.count ( );
		int32_t whole = newer ? size : ( size + 7 ) / 8 * 8;

		abc_natural ( to, static_cast < uint64_t > ( notes [ i ].kind ), newer ? 1 : 2 );
		abc_natural ( to, static_cast < uint64_t > ( whole ), 2 );
		abc_natural ( to, 0, newer ? 1 : 4 );

		if ( newer )
			abc_natural ( to, static_cast < uint64_t > ( i ), 2 );

		to.add ( notes [ i ].bytes.data ( ), size );

		for ( int32_t k = size; k < whole; k++ )
			to.push ( 0 );

	}

}

uint64_t tests::hdf_object_put ( hdf_out& to, stock::list < hdf_note >& notes, const stock::list < hdf_entry >& links ) {

	bool newer = to.style == hdf_style::NEW;
	int32_t values = 0;

	for ( const hdf_note& note : notes )
		values += note.kind == 12 ? 1 : 0;

	if ( to.style == hdf_style::DENSE && values > HDF_TESTS_FEW ) {

		hdf_pile pile;

		for ( const hdf_note& note : notes )
			pile.items.push ( note.bytes );

		notes.clear ( );
		notes.push ( hdf_pile_put ( to, pile ) );

	}

	if ( to.style == hdf_style::OLD && !links.empty ( ) )
		notes.push ( hdf_names_put ( to, links ) );
	else if ( to.style == hdf_style::DENSE && !links.empty ( ) ) {

		hdf_pile pile;

		pile.links = true;

		for ( int32_t i = 0; i < links.count ( ); i++ ) {

			stock::list < uint8_t > item;

			hdf_link_put ( item, links [ i ], i );
			pile.items.push ( stock::move ( item ) );

		}

		notes.push ( hdf_pile_put ( to, pile ) );

	} else {

		for ( int32_t i = 0; i < links.count ( ); i++ ) {

			hdf_note note;

			note.kind = 6;
			hdf_link_put ( note.bytes, links [ i ], i );
			notes.push ( stock::move ( note ) );

		}

	}

	int32_t split = notes.count ( ) > 3 ? notes.count ( ) / 2 : notes.count ( );
	stock::list < uint8_t > here;

	hdf_notes_put ( here, notes, 0, split, newer );

	if ( split < notes.count ( ) ) {

		stock::list < uint8_t > rest;
		stock::list < hdf_note > onward;

		if ( newer )
			hdf_letters ( rest, "OCHK" );

		hdf_notes_put ( rest, notes, split, notes.count ( ), newer );
		abc_natural ( rest, 0, newer ? 4 : 0 );
		onward.resize ( 1 );
		onward [ 0 ].kind = 16;
		abc_natural ( onward [ 0 ].bytes, hdf_here ( to ), 8 );
		abc_natural ( onward [ 0 ].bytes, static_cast < uint64_t > ( rest.count ( ) ), 8 );
		hdf_notes_put ( here, onward, 0, 1, newer );
		to.bytes.add ( rest.data ( ), rest.count ( ) );

	}

	uint64_t at = hdf_here ( to );

	if ( newer ) {

		hdf_letters ( to.bytes, "OHDR" );
		abc_natural ( to.bytes, 0x0602, 2 );
		abc_natural ( to.bytes, static_cast < uint64_t > ( here.count ( ) ), 4 );

	} else {

		abc_natural ( to.bytes, 1, 2 );
		abc_natural ( to.bytes, static_cast < uint64_t > ( notes.count ( ) + ( split < notes.count ( ) ? 1 : 0 ) ), 2 );
		abc_natural ( to.bytes, 1, 4 );
		abc_natural ( to.bytes, static_cast < uint64_t > ( here.count ( ) ), 8 );

	}

	to.bytes.add ( here.data ( ), here.count ( ) );
	abc_natural ( to.bytes, 0, newer ? 4 : 0 );

	return at;

}

tests::hdf_note tests::hdf_names_put ( hdf_out& to, const stock::list < hdf_entry >& links ) {

	stock::list < uint8_t > letters;
	stock::list < uint64_t > places;
	hdf_note made;

	abc_natural ( letters, 0, 8 );

	for ( const hdf_entry& link : links ) {

		places.push ( static_cast < uint64_t > ( letters.count ( ) ) );
		hdf_letters ( letters, link.name.get ( ) );
		letters.push ( 0 );

	}

	uint64_t data = hdf_here ( to );

	to.bytes.add ( letters.data ( ), letters.count ( ) );

	uint64_t heap = hdf_here ( to );

	hdf_letters ( to.bytes, "HEAP" );
	abc_natural ( to.bytes, 0, 4 );
	abc_natural ( to.bytes, static_cast < uint64_t > ( letters.count ( ) ), 8 );
	abc_natural ( to.bytes, 1, 8 );
	abc_natural ( to.bytes, data, 8 );

	uint64_t leaf = hdf_here ( to );

	hdf_letters ( to.bytes, "SNOD" );
	abc_natural ( to.bytes, 1, 2 );
	abc_natural ( to.bytes, static_cast < uint64_t > ( links.count ( ) ), 2 );

	for ( int32_t i = 0; i < links.count ( ); i++ ) {

		abc_natural ( to.bytes, places [ i ], 8 );
		abc_natural ( to.bytes, links [ i ].at, 8 );
		abc_natural ( to.bytes, 0, 8 );
		abc_natural ( to.bytes, 0, 8 );
		abc_natural ( to.bytes, 0, 8 );

	}

	uint64_t tree = hdf_here ( to );

	hdf_letters ( to.bytes, "TREE" );
	abc_natural ( to.bytes, 1 << 16, 4 );
	abc_natural ( to.bytes, HDF_TESTS_NONE, 8 );
	abc_natural ( to.bytes, HDF_TESTS_NONE, 8 );
	abc_natural ( to.bytes, 0, 8 );
	abc_natural ( to.bytes, leaf, 8 );
	abc_natural ( to.bytes, places.back ( ), 8 );
	made.kind = 17;
	abc_natural ( made.bytes, tree, 8 );
	abc_natural ( made.bytes, heap, 8 );

	return made;

}

tests::hdf_note tests::hdf_pile_put ( hdf_out& to, hdf_pile& pile ) {

	hdf_note made;
	int32_t depth = 0;
	int32_t count = pile.items.count ( );
	int64_t size = static_cast < int64_t > ( HDF_TESTS_START * HDF_TESTS_WIDTH ) << ( HDF_TESTS_ROWS - 1 );
	uint64_t root = hdf_pile_block ( to, pile, size, 0 );

	pile.record = pile.links ? 11 : 17;

	for ( ; ; depth++ ) {

		int32_t pointer = depth == 0 ? 0 : depth == 1 ? 9 : 9 + stock::hdf_width_of ( static_cast < uint64_t > ( pile.below [ depth - 1 ] ) );
		int64_t most = ( HDF_TESTS_NODE - 10 - pointer ) / ( pile.record + pointer );

		pile.most.push ( most );
		pile.below.push ( depth == 0 ? most : ( most + 1 ) * pile.below [ depth - 1 ] + most );

		if ( pile.below [ depth ] >= count )
			break;

	}

	uint64_t top = hdf_pile_node ( to, pile, depth, 0, count );
	int64_t children = depth == 0 ? 0 : ( count + pile.below [ depth - 1 ] + 1 ) / ( pile.below [ depth - 1 ] + 1 );
	uint64_t tree = hdf_here ( to );

	hdf_letters ( to.bytes, "BTHD" );
	to.bytes.push ( 0 );
	to.bytes.push ( pile.links ? 5 : 8 );
	abc_natural ( to.bytes, HDF_TESTS_NODE, 4 );
	abc_natural ( to.bytes, static_cast < uint64_t > ( pile.record ), 2 );
	abc_natural ( to.bytes, static_cast < uint64_t > ( depth ), 2 );
	abc_natural ( to.bytes, 0x2864, 2 );
	abc_natural ( to.bytes, top, 8 );
	abc_natural ( to.bytes, static_cast < uint64_t > ( depth == 0 ? count : children - 1 ), 2 );
	abc_natural ( to.bytes, static_cast < uint64_t > ( count ), 8 );
	abc_natural ( to.bytes, 0, 4 );

	uint64_t heap = hdf_here ( to );

	hdf_letters ( to.bytes, "FRHP" );
	abc_natural ( to.bytes, 0, 1 );
	abc_natural ( to.bytes, pile.links ? 7 : 8, 2 );
	abc_natural ( to.bytes, 0, 3 );
	abc_natural ( to.bytes, 1024, 4 );

	for ( int32_t i = 0; i < 12; i++ )
		abc_natural ( to.bytes, 0, 8 );

	abc_natural ( to.bytes, HDF_TESTS_WIDTH, 2 );
	abc_natural ( to.bytes, HDF_TESTS_START, 8 );
	abc_natural ( to.bytes, HDF_TESTS_DIRECT, 8 );
	abc_natural ( to.bytes, 32, 2 );
	abc_natural ( to.bytes, 1, 2 );
	abc_natural ( to.bytes, root, 8 );
	abc_natural ( to.bytes, HDF_TESTS_ROWS, 2 );
	abc_natural ( to.bytes, 0, 4 );
	made.kind = pile.links ? 2 : 21;
	abc_natural ( made.bytes, 0, 2 );
	abc_natural ( made.bytes, heap, 8 );
	abc_natural ( made.bytes, tree, 8 );

	return made;

}

uint64_t tests::hdf_pile_block ( hdf_out& to, hdf_pile& pile, int64_t size, uint64_t base ) {

	stock::list < uint8_t > made;

	if ( pile.next >= pile.items.count ( ) )
		return HDF_TESTS_NONE;

	if ( size <= HDF_TESTS_DIRECT ) {

		hdf_letters ( made, "FHDB" );
		abc_natural ( made, 0, 1 );
		abc_natural ( made, 0, 8 );
		abc_natural ( made, base, 4 );

		for ( ; pile.next < pile.items.count ( ) && made.count ( ) + pile.items [ pile.next ].count ( ) <= size; pile.next++ ) {

			pile.offsets.push ( base + static_cast < uint64_t > ( made.count ( ) ) );
			made.add ( pile.items [ pile.next ].data ( ), pile.items [ pile.next ].count ( ) );

		}

		made.resize ( static_cast < int32_t > ( size ) );

	} else {

		int64_t row_size = HDF_TESTS_START;
		uint64_t inside = base;

		hdf_letters ( made, "FHIB" );
		abc_natural ( made, 0, 1 );
		abc_natural ( made, 0, 8 );
		abc_natural ( made, base, 4 );

		for ( int32_t row = 0; inside < base + static_cast < uint64_t > ( size ); row++ ) {

			if ( row > 1 )
				row_size *= 2;

			for ( int32_t i = 0; i < HDF_TESTS_WIDTH; i++ ) {

				abc_natural ( made, hdf_pile_block ( to, pile, row_size, inside ), 8 );
				inside += static_cast < uint64_t > ( row_size );

			}

		}

		abc_natural ( made, 0, 4 );

	}

	uint64_t at = hdf_here ( to );

	to.bytes.add ( made.data ( ), made.count ( ) );

	return at;

}

uint64_t tests::hdf_pile_node ( hdf_out& to, const hdf_pile& pile, int32_t depth, int32_t first, int32_t count ) {

	stock::list < uint8_t > records;
	stock::list < uint8_t > children;
	int32_t inside = depth == 0 ? 0 : static_cast < int32_t > ( pile.below [ depth - 1 ] );

	for ( int32_t i = 0; i <= count; i++ ) {

		if ( depth > 0 ) {

			int32_t taken = stock::min ( inside, count - i );
			int32_t direct = depth == 1 ? taken : ( taken + static_cast < int32_t > ( pile.below [ depth - 2 ] ) + 1 ) / ( static_cast < int32_t > ( pile.below [ depth - 2 ] ) + 1 ) - 1;

			abc_natural ( children, hdf_pile_node ( to, pile, depth - 1, first + i, taken ), 8 );
			abc_natural ( children, static_cast < uint64_t > ( direct ), 1 );

			if ( depth > 1 )
				abc_natural ( children, static_cast < uint64_t > ( taken ), stock::hdf_width_of ( static_cast < uint64_t > ( pile.below [ depth - 1 ] ) ) );

			i += taken;

		}

		if ( i >= count )
			break;

		int32_t which = first + i;

		if ( pile.links )
			abc_natural ( records, 0, 4 );

		abc_natural ( records, 0, 1 );
		abc_natural ( records, pile.offsets [ which ], 4 );
		abc_natural ( records, static_cast < uint64_t > ( pile.items [ which ].count ( ) ), 2 );

		if ( !pile.links ) {

			abc_natural ( records, 0, 2 );
			abc_natural ( records, static_cast < uint64_t > ( which ), 4 );
			abc_natural ( records, 0, 4 );

		}

	}

	uint64_t at = hdf_here ( to );

	hdf_letters ( to.bytes, depth > 0 ? "BTIN" : "BTLF" );
	to.bytes.push ( 0 );
	to.bytes.push ( pile.links ? 5 : 8 );
	to.bytes.add ( records.data ( ), records.count ( ) );
	to.bytes.add ( children.data ( ), children.count ( ) );
	to.bytes.resize ( static_cast < int32_t > ( at ) + HDF_TESTS_NODE );

	return at;

}

uint64_t tests::hdf_data_put ( hdf_out& to, stock::hdf_kind kind, int32_t size, const uint8_t* from, int64_t count ) {

	stock::list < hdf_note > notes;
	hdf_note type;
	hdf_note space;
	hdf_note layout;

	type.kind = 3;
	hdf_type_put ( type.bytes, kind, size );
	space.kind = 1;
	hdf_space_put ( space.bytes, count, false, to.style == hdf_style::NEW );
	notes.push ( type );
	notes.push ( space );

	if ( to.style == hdf_style::DENSE && count > 0 ) {

		hdf_note filters;

		filters.kind = 11;
		abc_natural ( filters.bytes, 0x0301, 8 );
		abc_natural ( filters.bytes, 2, 6 );
		abc_natural ( filters.bytes, 1, 2 );
		abc_natural ( filters.bytes, static_cast < uint64_t > ( size ), 8 );
		abc_natural ( filters.bytes, 1 | 8 << 16, 6 );
		abc_natural ( filters.bytes, 1, 2 );
		hdf_letters ( filters.bytes, "deflate" );
		filters.bytes.push ( 0 );
		abc_natural ( filters.bytes, 9, 8 );
		abc_natural ( filters.bytes, 3, 8 );
		notes.push ( filters );
		notes.push ( hdf_chunks_put ( to, size, from, count ) );

	} else {

		uint64_t at = hdf_here ( to );

		layout.kind = 8;
		abc_natural ( layout.bytes, 0x0103, 2 );
		abc_natural ( layout.bytes, count > 0 ? at : HDF_TESTS_NONE, 8 );
		abc_natural ( layout.bytes, static_cast < uint64_t > ( count * size ), 8 );
		to.bytes.add ( from, static_cast < int32_t > ( count * size ) );
		notes.push ( layout );

	}

	return hdf_object_put ( to, notes, { } );

}

tests::hdf_note tests::hdf_chunks_put ( hdf_out& to, int32_t size, const uint8_t* from, int64_t count ) {

	stock::list < uint8_t > keys;
	hdf_note made;
	int32_t chunks = 0;

	for ( int64_t first = 0; first < count; first += HDF_TESTS_CHUNK, chunks++ ) {

		stock::list < uint8_t > plain;
		stock::list < uint8_t > mixed;
		stock::list < uint8_t > packed;

		plain.add ( from + first * size, static_cast < int32_t > ( stock::min ( count - first, static_cast < int64_t > ( HDF_TESTS_CHUNK ) ) ) * size );
		plain.resize ( HDF_TESTS_CHUNK * size );

		for ( int32_t b = 0; b < size; b++ )
			for ( int32_t i = 0; i < HDF_TESTS_CHUNK; i++ )
				mixed.push ( plain [ i * size + b ] );

		bool whole = chunks % 3 == 2;

		if ( whole )
			packed = mixed;
		else
			stock::deflate_zlib ( mixed.data ( ), mixed.count ( ), packed );

		abc_natural ( packed, 0, 4 );
		abc_natural ( keys, static_cast < uint64_t > ( packed.count ( ) ), 4 );
		abc_natural ( keys, whole ? 2 : 0, 4 );
		abc_natural ( keys, static_cast < uint64_t > ( first ), 8 );
		abc_natural ( keys, 0, 8 );
		abc_natural ( keys, hdf_here ( to ), 8 );
		to.bytes.add ( packed.data ( ), packed.count ( ) );

	}

	uint64_t tree = hdf_here ( to );

	hdf_letters ( to.bytes, "TREE" );
	abc_natural ( to.bytes, 1u | static_cast < uint64_t > ( chunks ) << 16, 4 );
	abc_natural ( to.bytes, HDF_TESTS_NONE, 8 );
	abc_natural ( to.bytes, HDF_TESTS_NONE, 8 );
	to.bytes.add ( keys.data ( ), keys.count ( ) );
	made.kind = 8;
	abc_natural ( made.bytes, 0x020203, 3 );
	abc_natural ( made.bytes, tree, 8 );
	abc_natural ( made.bytes, HDF_TESTS_CHUNK, 4 );
	abc_natural ( made.bytes, static_cast < uint64_t > ( size ), 4 );

	return made;

}

void tests::hdf_sample_put ( hdf_out& to, models::archive& from, const models::archive_property& one, int32_t sample, const stock::text& name, stock::list < hdf_note >& notes, stock::list < hdf_entry >& links ) {

	models::archive_piece piece;
	int32_t width = stock::max ( models::archive_width ( one.pod ), 1 );
	stock::hdf_kind kind = one.pod >= models::archive_pod::REAL16 && one.pod <= models::archive_pod::REAL64 ? stock::hdf_kind::REAL : stock::hdf_kind::WHOLE;

	models::archive_sample ( from, one, sample, piece );

	if ( one.kind == models::archive_kind::ARRAY )
		links.push ( { name, hdf_data_put ( to, kind, width, from.bytes + piece.at, piece.size / width ) } );
	else
		notes.push ( hdf_value_note ( name, kind, width, from.bytes + piece.at, piece.size / width, one.extent == 1, to.style ) );

}

uint64_t tests::hdf_values_put ( hdf_out& to, models::archive& from, uint64_t group ) {

	stock::list < models::archive_property > values;
	stock::list < hdf_note > notes;
	stock::list < hdf_entry > links;

	models::archive_properties ( from, group, values );

	for ( const models::archive_property& one : values ) {

		stock::text info = stock::writer ( ).add ( one.name ).add ( ".info" ).take ( );
		stock::list < uint32_t > facts;
		uint32_t packed = one.kind == models::archive_kind::COMPOUND ? 0u : one.kind == models::archive_kind::ARRAY ? 3u : 1u;

		if ( packed ) {

			packed |= static_cast < uint32_t > ( one.pod ) << 2 | static_cast < uint32_t > ( one.extent ) << 8;
			packed |= ( one.timing > 0 ? 64u : 0u ) | ( one.samples > 1 && one.first == 1 && one.last == one.samples - 1 ? 128u : 0u );
			facts.push ( packed );

			if ( one.samples > 1 )
				facts.push ( static_cast < uint32_t > ( one.samples ) );

			if ( one.last > 0 && !( packed & 128u ) ) {

				facts.push ( static_cast < uint32_t > ( one.first ) );
				facts.push ( static_cast < uint32_t > ( one.last ) );

			}

			if ( one.timing > 0 )
				facts.push ( static_cast < uint32_t > ( one.timing ) );

		} else
			facts.push ( 0 );

		notes.push ( hdf_facts_note ( info, facts, to.style ) );

		if ( !one.notes.empty ( ) )
			notes.push ( hdf_value_note ( stock::writer ( ).add ( one.name ).add ( ".meta" ).take ( ), stock::hdf_kind::WORDS, one.notes.size ( ), one.notes.get ( ), 1, true, to.style ) );

		if ( !packed ) {

			links.push ( { one.name, hdf_values_put ( to, from, one.group ) } );
			continue;

		}

		if ( one.samples > 0 )
			hdf_sample_put ( to, from, one, 0, stock::writer ( ).add ( one.name ).add ( ".smp0" ).take ( ), notes, links );

		if ( one.last > 0 ) {

			stock::list < hdf_note > rest;
			stock::list < hdf_entry > moments;

			for ( int32_t i = stock::max ( one.first, 1 ); i <= one.last; i++ )
				hdf_sample_put ( to, from, one, i, stock::writer ( ).padded ( i, 4, '0' ).take ( ), rest, moments );

			links.push ( { stock::writer ( ).add ( one.name ).add ( ".smpi" ).take ( ), hdf_object_put ( to, rest, moments ) } );

		}

	}

	return hdf_object_put ( to, notes, links );

}

uint64_t tests::hdf_object_from ( hdf_out& to, models::archive& from, int32_t object ) {

	stock::list < hdf_note > notes;
	stock::list < hdf_entry > links;
	stock::list < uint32_t > none;

	none.push ( 0 );
	notes.push ( hdf_facts_note ( ".prop.info", none, to.style ) );

	if ( object >= 0 && !from.objects [ object ].schema.empty ( ) ) {

		stock::text said = stock::writer ( ).add ( "schema=" ).add ( from.objects [ object ].schema ).take ( );

		notes.push ( hdf_value_note ( ".prop.meta", stock::hdf_kind::WORDS, said.size ( ), said.get ( ), 1, true, to.style ) );

	}

	links.push ( { ".prop", hdf_values_put ( to, from, object >= 0 ? from.objects [ object ].values : 0 ) } );

	for ( int32_t i = 0; i < from.objects.count ( ); i++ )
		if ( from.objects [ i ].parent == object )
			links.push ( { from.objects [ i ].name, hdf_object_from ( to, from, i ) } );

	return hdf_object_put ( to, notes, links );

}

bool tests::hdf_from ( const stock::list < uint8_t >& newer, hdf_out& to ) {

	models::archive from;
	stock::list < hdf_note > notes;
	stock::list < hdf_entry > links;

	if ( !models::archive_open ( newer.data ( ), newer.count ( ), from ) )
		return false;

	to.bytes.resize ( 96 );
	links.push ( { "ABC", hdf_object_from ( to, from, -1 ) } );

	for ( int32_t i = 1; i < from.timings.count ( ); i++ ) {

		const models::archive_timing& one = from.timings [ i ];
		uint32_t count = one.cycle > ARCHIVE_ACYCLIC ? 0xFFFFFFFFu : static_cast < uint32_t > ( one.times.count ( ) );

		notes.push ( hdf_value_note ( stock::writer ( ).number ( i ).add ( ".time" ).take ( ), stock::hdf_kind::REAL, 8, one.times.data ( ), one.times.count ( ), false, to.style ) );

		if ( count > 1 )
			notes.push ( hdf_value_note ( stock::writer ( ).number ( i ).add ( ".tspc" ).take ( ), stock::hdf_kind::WHOLE, 4, &count, 1, true, to.style ) );

		if ( one.cycle < ARCHIVE_ACYCLIC )
			notes.push ( hdf_value_note ( stock::writer ( ).number ( i ).add ( ".ttpc" ).take ( ), stock::hdf_kind::REAL, 8, &one.cycle, 1, true, to.style ) );

	}

	hdf_finish ( to, hdf_object_put ( to, notes, links ) );

	return true;

}

void tests::hdf_finish ( hdf_out& to, uint64_t root ) {

	stock::list < uint8_t > head;

	hdf_letters ( head, "\x89HDF\r\n\x1A\n" );

	if ( to.style == hdf_style::NEW ) {

		abc_natural ( head, 0x080802, 4 );
		abc_natural ( head, 0, 8 );
		abc_natural ( head, HDF_TESTS_NONE, 8 );
		abc_natural ( head, static_cast < uint64_t > ( to.bytes.count ( ) ), 8 );
		abc_natural ( head, root, 8 );

	} else {

		abc_natural ( head, 0x0008080000000000ull, 8 );
		abc_natural ( head, 0x100004, 8 );
		abc_natural ( head, 0, 8 );
		abc_natural ( head, HDF_TESTS_NONE, 8 );
		abc_natural ( head, static_cast < uint64_t > ( to.bytes.count ( ) ), 8 );
		abc_natural ( head, HDF_TESTS_NONE, 8 );
		abc_natural ( head, 0, 8 );
		abc_natural ( head, root, 8 );

	}

	stock::bytes_copy ( to.bytes.data ( ), head.data ( ), head.count ( ) );

}

bool tests::hdf_same ( const models::model& a, const models::model& b ) {

	bool same = a.vertices.count ( ) == b.vertices.count ( ) && a.indices.count ( ) == b.indices.count ( ) && a.nodes.count ( ) == b.nodes.count ( ) && a.parts.count ( ) == b.parts.count ( ) && a.morphs.count ( ) == b.morphs.count ( ) && a.clips.count ( ) == b.clips.count ( );

	same = same && stock::bytes_equal ( a.vertices.data ( ), b.vertices.data ( ), a.vertices.count ( ) * static_cast < int64_t > ( sizeof ( models::model_vertex ) ) );
	same = same && stock::bytes_equal ( a.indices.data ( ), b.indices.data ( ), a.indices.count ( ) * 4ll );

	for ( int32_t i = 0; same && i < a.nodes.count ( ); i++ )
		same = a.nodes [ i ].name == b.nodes [ i ].name && a.nodes [ i ].parent == b.nodes [ i ].parent;

	for ( int32_t i = 0; same && i < a.parts.count ( ); i++ )
		same = a.parts [ i ].material == b.parts [ i ].material && a.parts [ i ].index_count == b.parts [ i ].index_count;

	for ( int32_t i = 0; same && i < a.morphs.count ( ); i++ )
		same = a.morphs [ i ].positions.count ( ) == b.morphs [ i ].positions.count ( ) && stock::bytes_equal ( a.morphs [ i ].positions.data ( ), b.morphs [ i ].positions.data ( ), a.morphs [ i ].positions.count ( ) * 4ll );

	for ( int32_t i = 0; same && i < a.clips.count ( ); i++ ) {

		same = a.clips [ i ].channels.count ( ) == b.clips [ i ].channels.count ( );

		for ( int32_t k = 0; same && k < a.clips [ i ].channels.count ( ); k++ ) {

			const models::model_channel& one = a.clips [ i ].channels [ k ];
			const models::model_channel& other = b.clips [ i ].channels [ k ];

			same = one.node == other.node && one.times.count ( ) == other.times.count ( ) && one.values.count ( ) == other.values.count ( );
			same = same && stock::bytes_equal ( one.times.data ( ), other.times.data ( ), one.times.count ( ) * 4ll ) && stock::bytes_equal ( one.values.data ( ), other.values.data ( ), one.values.count ( ) * 4ll );

		}

	}

	return same;

}

void tests::hdf_reads_long_lists ( check& report ) {

	for ( int32_t style = 0; style < static_cast < int32_t > ( hdf_style::COUNT ); style++ ) {

		hdf_out to;
		stock::list < hdf_note > notes;
		stock::list < hdf_entry > links;
		stock::hdf_file from;
		stock::hdf_object root;

		to.style = static_cast < hdf_style > ( style );
		to.bytes.resize ( 96 );

		for ( int32_t i = 0; i < HDF_TESTS_MANY; i++ )
			links.push ( { stock::writer ( ).add ( "thing " ).number ( i ).take ( ), 96 } );

		for ( int32_t i = 0; i < 60; i++ )
			notes.push ( hdf_value_note ( stock::writer ( ).add ( "value " ).number ( i ).take ( ), stock::hdf_kind::WHOLE, 4, &i, 1, true, to.style ) );

		hdf_finish ( to, hdf_object_put ( to, notes, links ) );

		bool read = stock::hdf_open ( to.bytes.data ( ), to.bytes.count ( ), from ) && stock::hdf_read ( from, from.root, root );
		bool right = read && root.links.count ( ) == HDF_TESTS_MANY && root.values.count ( ) == 60;

		report.expect ( read, from.why.get ( ) );

		for ( int32_t i = 0; right && i < HDF_TESTS_MANY; i++ )
			right = root.links [ i ].name == links [ i ].name;

		for ( int32_t i = 0; right && i < 60; i++ ) {

			stock::list < uint8_t > data;

			right = stock::hdf_value_load ( from, root.values [ i ], data ) && data.count ( ) == 4 && data [ 0 ] == i;

		}

		report.expect ( right, stock::writer ( ).add ( "form " ).number ( style ).add ( " gives " ).number ( root.links.count ( ) ).add ( " names and " ).number ( root.values.count ( ) ).add ( " values in their order" ).take ( ).get ( ) );

	}

}

void tests::hdf_reads_packed_numbers ( check& report ) {

	stock::list < uint32_t > numbers;

	for ( uint32_t i = 0; i < 137; i++ )
		numbers.push ( i * 0x01030507u );

	for ( int32_t style = 0; style < static_cast < int32_t > ( hdf_style::COUNT ); style++ ) {

		hdf_out to;
		stock::hdf_file from;
		stock::hdf_object data;
		stock::list < uint8_t > read;

		to.style = static_cast < hdf_style > ( style );
		to.bytes.resize ( 96 );
		hdf_finish ( to, hdf_data_put ( to, stock::hdf_kind::WHOLE, 4, reinterpret_cast < const uint8_t* > ( numbers.data ( ) ), numbers.count ( ) ) );

		bool fine = stock::hdf_open ( to.bytes.data ( ), to.bytes.count ( ), from ) && stock::hdf_read ( from, from.root, data ) && stock::hdf_load ( from, data, read );

		report.expect ( fine && read.count ( ) == numbers.count ( ) * 4 && stock::bytes_equal ( read.data ( ), numbers.data ( ), read.count ( ) ), fine ? "the numbers come back" : from.why.get ( ) );

	}

}

void tests::hdf_alembic_is_the_same ( check& report ) {

	const int32_t lengths [ 3 ] = { 1, 5, 40 };

	for ( int32_t style = 0; style < static_cast < int32_t > ( hdf_style::COUNT ); style++ )
		for ( int32_t frames : lengths ) {

			abc_out file;
			hdf_out older;
			models::model wanted;
			models::model shape;
			stock::text why;

			older.style = static_cast < hdf_style > ( style );
			abc_flag ( file, frames, false );
			report.expect ( models::alembic_read ( file.bytes.data ( ), file.bytes.count ( ), wanted, why ) && hdf_from ( file.bytes, older ), "the newer file is written again as an older one" );

			bool read = models::alembic_read ( older.bytes.data ( ), older.bytes.count ( ), shape, why );

			report.expect ( read && hdf_same ( wanted, shape ), read ? stock::writer ( ).add ( "form " ).number ( style ).add ( " with " ).number ( frames ).add ( " frames is the same model" ).take ( ).get ( ) : why.get ( ) );

		}

}

void tests::hdf_alembic_says_why_not ( check& report ) {

	hdf_out to;
	stock::list < hdf_note > notes;
	models::model shape;
	stock::text why;

	to.bytes.resize ( 96 );
	hdf_finish ( to, hdf_object_put ( to, notes, { } ) );

	bool read = models::alembic_read ( to.bytes.data ( ), to.bytes.count ( ), shape, why );

	report.expect ( !read && why == "it is an HDF5 file, but no Alembic file", why.get ( ) );
	read = models::alembic_read ( to.bytes.data ( ), 60, shape, why );
	report.expect ( !read && why == "its head is damaged", why.get ( ) );

}

void tests::hdf_alembic_survives_damage ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 0x4DFull );
	abc_out file;

	abc_flag ( file, 5, false );

	for ( int32_t style = 0; style < static_cast < int32_t > ( hdf_style::COUNT ); style++ ) {

		hdf_out whole;
		int32_t refused = 0;
		bool fine = true;

		whole.style = static_cast < hdf_style > ( style );
		report.expect ( hdf_from ( file.bytes, whole ), "the file is written" );

		for ( int32_t round = 0; round < HDF_TESTS_DAMAGED; round++ ) {

			stock::list < uint8_t > bytes = whole.bytes;
			models::model shape;
			stock::text why;
			uint32_t size = static_cast < uint32_t > ( bytes.count ( ) );

			for ( uint32_t k = 0, count = 1 + stock::random_below ( dice, 8 ); k < count; k++ )
				bytes [ static_cast < int32_t > ( stock::random_below ( dice, size ) ) ] = round % 2 == 0 ? static_cast < uint8_t > ( stock::random_below ( dice, 32 ) ) : static_cast < uint8_t > ( stock::random_next ( dice ) );

			if ( round % 9 == 0 )
				bytes.cut ( static_cast < int32_t > ( stock::random_below ( dice, size ) ) );

			bool read = models::alembic_read ( bytes.data ( ), bytes.count ( ), shape, why );

			refused += read ? 0 : 1;
			fine = fine && ( read ? models::model_valid ( shape, why ) : !why.empty ( ) );

		}

		report.expect ( fine && refused > HDF_TESTS_DAMAGED / 6 && refused < HDF_TESTS_DAMAGED, stock::writer ( ).add ( "damaged files are refused with a reason or read whole, " ).number ( refused ).add ( " refused" ).take ( ).get ( ) );

	}

}

void tests::hdf_tests ( suite& into ) {

	into.add ( "hdf_reads_long_lists", hdf_reads_long_lists );
	into.add ( "hdf_reads_packed_numbers", hdf_reads_packed_numbers );
	into.add ( "hdf_alembic_is_the_same", hdf_alembic_is_the_same );
	into.add ( "hdf_alembic_says_why_not", hdf_alembic_says_why_not );
	into.add ( "hdf_alembic_survives_damage", hdf_alembic_survives_damage );

}