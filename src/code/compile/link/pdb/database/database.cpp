#include "code/compile/link/pdb/database/database.h"
#include "code/compile/link/image/image.h"
#include "code/compile/link/layout/layout.h"
#include "code/compile/link/pdb/container/container.h"
#include "code/compile/link/reaches/reaches.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/sha/sha.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"

stock::text code::database_path ( const stock::text& output ) {

	stock::text folder;
	stock::text own = stock::path_normalize ( output );

	os::folder_current ( folder );
	return codeview_path ( folder, stock::path_join ( stock::path_parent ( own ), stock::writer ( ).add ( stock::path_stem ( own ) ).add ( ".pdb" ).take ( ) ) );

}

int64_t code::database_entry_size ( const stock::text& path ) {

	return DATABASE_ENTRY_SIZE + 24 + path.size ( ) + 1;

}

void code::database_info ( stock::list < uint8_t >& out ) {

	const char names [ ] = "/LinkInfo\0/names";
	const uint32_t starts [ 2 ] = { 0, 10 };
	const uint32_t streams [ 2 ] = { DATABASE_LINK_INFO, DATABASE_NAMES };
	const uint32_t room = 8;
	int32_t held [ room ] = { -1, -1, -1, -1, -1, -1, -1, -1 };
	uint32_t present = 0;

	coff_push32 ( out, DATABASE_VERSION );
	coff_push32 ( out, 0 );
	coff_push32 ( out, 1 );
	coff_push_zeros ( out, DATABASE_ID_SIZE );
	coff_push32 ( out, sizeof ( names ) );
	out.add ( reinterpret_cast < const uint8_t* > ( names ), sizeof ( names ) );

	for ( int32_t i = 0; i < 2; i++ ) {

		uint32_t slot = ( hashes_text ( names + starts [ i ], stock::length ( names + starts [ i ] ) ) & 0xFFFF ) % room;

		while ( held [ slot ] >= 0 )
			slot = ( slot + 1 ) % room;

		held [ slot ] = i;
		present |= 1u << slot;

	}

	coff_push32 ( out, 2 );
	coff_push32 ( out, room );
	coff_push32 ( out, 1 );
	coff_push32 ( out, present );
	coff_push32 ( out, 0 );

	for ( int32_t one : held ) {

		if ( one < 0 )
			continue;

		coff_push32 ( out, starts [ one ] );
		coff_push32 ( out, streams [ one ] );

	}

	coff_push32 ( out, 0 );
	coff_push32 ( out, DATABASE_FEATURES );

}

void code::database_globals ( const pdb_writing& w, stock::list < uint8_t >& out ) {

	stock::list < hashes_symbol > symbols;

	for ( int32_t i = 0; i < w.globals.names.count ( ); i += 2 )
		symbols.push ( { w.globals.names [ i ], reinterpret_cast < const char* > ( w.globals.records.data ( ) ) + w.globals.names [ i + 1 ] } );

	hashes_write_symbols ( symbols, out );

}

void code::database_publics ( pdb_writing& w, stock::list < uint8_t >& out ) {

	const link_state& s = *w.s;
	stock::list < database_public > places;
	stock::list < hashes_symbol > symbols;
	stock::list < uint8_t > hashes;

	for ( int32_t g = 0; g < s.globals.count ( ); g++ ) {

		int64_t rva = 0;
		bool absolute = false;
		stock::list < uint8_t > record;

		if ( !link_defined ( s.globals [ g ] ) || !layout_global_address ( s, g, rva, absolute, 0 ) || absolute )
			continue;

		int32_t output = layout_output_at ( s, rva );

		if ( output < 0 )
			continue;

		database_public& made = places.emplace ( );

		made.at = static_cast < uint32_t > ( w.globals.records.count ( ) );
		made.section = static_cast < uint16_t > ( s.outputs [ output ].number );
		made.offset = static_cast < uint32_t > ( rva - s.outputs [ output ].rva );
		codeview_begin ( record, PDB_SYMBOL_PUBLIC );
		coff_push32 ( record, output == LINK_OUT_TEXT ? DATABASE_FUNCTION : 0 );
		coff_push32 ( record, made.offset );
		coff_push16 ( record, made.section );
		codeview_text ( record, s.globals [ g ].name.get ( ) );
		codeview_end ( record, 0 );
		w.globals.records.add ( record.data ( ), record.count ( ) );

	}

	for ( const database_public& one : places )
		symbols.push ( { one.at, reinterpret_cast < const char* > ( w.globals.records.data ( ) ) + one.at + 14 } );

	hashes_write_symbols ( symbols, hashes );
	stock::sort_stable ( places, [ ] ( const database_public& a, const database_public& b ) {

		return a.section != b.section ? a.section < b.section : a.offset < b.offset;

	} );
	coff_push32 ( out, static_cast < uint32_t > ( hashes.count ( ) ) );
	coff_push32 ( out, static_cast < uint32_t > ( places.count ( ) * 4 ) );
	coff_push_zeros ( out, 20 );
	out.add ( hashes.data ( ), hashes.count ( ) );

	for ( const database_public& one : places )
		coff_push32 ( out, one.at );

}

void code::database_piece ( const link_state& s, const link_piece* piece, int32_t module, stock::list < uint8_t >& out ) {

	coff_push32 ( out, piece ? static_cast < uint32_t > ( s.outputs [ piece->output ].number ) : 0xFFFF );
	coff_push32 ( out, piece ? static_cast < uint32_t > ( piece->rva - s.outputs [ piece->output ].rva ) : 0 );
	coff_push32 ( out, piece ? static_cast < uint32_t > ( piece->size ) : 0xFFFFFFFFu );
	coff_push32 ( out, piece ? s.outputs [ piece->output ].flags : 0 );
	coff_push32 ( out, static_cast < uint32_t > ( module ) );
	coff_push64 ( out, 0 );

}

void code::database_modules ( pdb_writing& w, stock::list < uint8_t >& out ) {

	const link_state& s = *w.s;
	stock::list < int32_t > first;

	first.fill ( w.modules.count ( ), -1 );

	for ( int32_t p = 0; p < s.pieces.count ( ); p++ )
		if ( s.pieces [ p ].input >= 0 && s.pieces [ p ].output == LINK_OUT_TEXT && first [ s.pieces [ p ].input ] < 0 )
			first [ s.pieces [ p ].input ] = p;

	for ( int32_t i = 0; i < w.modules.count ( ); i++ ) {

		const pdb_module& one = w.modules [ i ];

		coff_push32 ( out, 0 );
		database_piece ( s, first [ i ] >= 0 ? &s.pieces [ first [ i ] ] : nullptr, i, out );
		coff_push16 ( out, 0 );
		coff_push16 ( out, static_cast < uint16_t > ( DATABASE_FIRST_MODULE + i ) );
		coff_push32 ( out, static_cast < uint32_t > ( one.symbols.count ( ) ) );
		coff_push32 ( out, 0 );
		coff_push32 ( out, static_cast < uint32_t > ( one.lines.count ( ) ) );
		coff_push32 ( out, static_cast < uint32_t > ( one.files.count ( ) ) );
		coff_push_zeros ( out, 12 );
		out.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) + 1 );
		out.add ( reinterpret_cast < const uint8_t* > ( one.from.get ( ) ), one.from.size ( ) + 1 );
		coff_push_zeros ( out, -out.count ( ) & 3 );

	}

}

void code::database_pieces ( const pdb_writing& w, stock::list < uint8_t >& out ) {

	const link_state& s = *w.s;

	coff_push32 ( out, DATABASE_PIECES_VERSION );

	for ( const link_output& output : s.outputs ) {

		for ( int32_t p : output.pieces ) {

			const link_piece& one = s.pieces [ p ];

			if ( one.size > 0 )
				database_piece ( s, &one, one.input >= 0 ? one.input : s.inputs.count ( ), out );

		}

	}

}

void code::database_section_map ( const link_state& s, stock::list < uint8_t >& out ) {

	uint16_t count = 1;

	coff_push32 ( out, 0 );

	for ( int32_t o = 0; o < LINK_OUT_COUNT; o++ ) {

		const link_output& one = s.outputs [ o ];

		if ( !image_holds ( s, o ) )
			continue;

		uint16_t marks = static_cast < uint16_t > ( 0x108 | ( one.flags & COFF_READ ? 1 : 0 ) | ( one.flags & COFF_WRITE ? 2 : 0 ) | ( one.flags & COFF_EXECUTE ? 4 : 0 ) );

		coff_push32 ( out, marks );
		coff_push16 ( out, 0 );
		coff_push16 ( out, count++ );
		coff_push32 ( out, 0xFFFFFFFFu );
		coff_push32 ( out, 0 );
		coff_push32 ( out, static_cast < uint32_t > ( one.virtual_size ) );

	}

	coff_push32 ( out, 0x208 );
	coff_push16 ( out, 0 );
	coff_push16 ( out, count );
	coff_push32 ( out, 0xFFFFFFFFu );
	coff_push32 ( out, 0 );
	coff_push32 ( out, 0xFFFFFFFFu );
	coff_put16 ( out.data ( ), count );
	coff_put16 ( out.data ( ) + 2, count );

}

void code::database_files ( const pdb_writing& w, stock::list < uint8_t >& out ) {

	hashes_names names;
	stock::list < uint8_t > places;
	int32_t before = 0;

	coff_push16 ( out, static_cast < uint16_t > ( w.modules.count ( ) ) );
	coff_push16 ( out, 0 );

	for ( const pdb_module& one : w.modules ) {

		coff_push16 ( out, static_cast < uint16_t > ( before ) );
		before += one.files.count ( );

	}

	for ( const pdb_module& one : w.modules ) {

		coff_push16 ( out, static_cast < uint16_t > ( one.files.count ( ) ) );

		for ( const stock::text& file : one.files )
			coff_push32 ( places, hashes_name ( names, file ) );

	}

	coff_put16 ( out.data ( ) + 2, static_cast < uint16_t > ( before ) );
	out.add ( places.data ( ), places.count ( ) );
	out.add ( names.letters.data ( ), names.letters.count ( ) );
	coff_push_zeros ( out, -out.count ( ) & 3 );

}

void code::database_program ( pdb_writing& w, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > parts [ 5 ];
	hashes_names none;

	database_modules ( w, parts [ 0 ] );
	database_pieces ( w, parts [ 1 ] );
	database_section_map ( *w.s, parts [ 2 ] );
	database_files ( w, parts [ 3 ] );
	hashes_name ( none, stock::text ( ) );
	hashes_write_names ( none, parts [ 4 ] );
	coff_push_zeros ( parts [ 4 ], -parts [ 4 ].count ( ) & 3 );
	coff_push32 ( out, 0xFFFFFFFFu );
	coff_push32 ( out, DATABASE_PROGRAM_VERSION );
	coff_push32 ( out, 1 );
	coff_push16 ( out, DATABASE_GLOBALS );
	coff_push16 ( out, DATABASE_BUILD );
	coff_push16 ( out, DATABASE_PUBLICS );
	coff_push16 ( out, 0 );
	coff_push16 ( out, DATABASE_RECORDS );
	coff_push16 ( out, 0 );

	for ( int32_t i = 0; i < 4; i++ )
		coff_push32 ( out, static_cast < uint32_t > ( parts [ i ].count ( ) ) );

	coff_push64 ( out, 0 );
	coff_push32 ( out, 22 );
	coff_push32 ( out, static_cast < uint32_t > ( parts [ 4 ].count ( ) ) );
	coff_push16 ( out, 0 );
	coff_push16 ( out, reaches_machine_of ( w.s->options.processor ) );
	coff_push32 ( out, 0 );

	for ( const stock::list < uint8_t >& part : parts )
		out.add ( part.data ( ), part.count ( ) );

	for ( int32_t i = 0; i < 11; i++ )
		coff_push16 ( out, i == 5 ? DATABASE_SECTIONS : 0xFFFF );

}

void code::database_sign ( link_state& s, const uint8_t* id ) {

	const link_piece& piece = s.pieces [ s.made [ LINK_MADE_NOTES ] ];
	uint8_t* at = layout_bytes_at ( s, piece.rva, piece.size );
	uint32_t file_at = static_cast < uint32_t > ( s.headers );

	for ( int32_t o = 0; o < piece.output; o++ )
		file_at += static_cast < uint32_t > ( s.outputs [ o ].raw_size );

	file_at += static_cast < uint32_t > ( piece.rva - s.outputs [ piece.output ].rva );
	coff_put32 ( at + 4, coff_get32 ( id ) );
	coff_put32 ( at + 12, 2 );
	coff_put32 ( at + 16, static_cast < uint32_t > ( piece.size - DATABASE_ENTRY_SIZE ) );
	coff_put32 ( at + 20, static_cast < uint32_t > ( piece.rva + DATABASE_ENTRY_SIZE ) );
	coff_put32 ( at + 24, file_at + DATABASE_ENTRY_SIZE );
	at += DATABASE_ENTRY_SIZE;
	coff_put32 ( at, DATABASE_MARK );
	stock::bytes_copy ( at + 4, id, DATABASE_ID_SIZE );
	coff_put32 ( at + 20, 1 );
	stock::bytes_copy ( at + 24, s.options.notes_path.get ( ), s.options.notes_path.size ( ) + 1 );
	s.directories [ LINK_DIRECTORY_NOTES * 2 ] = piece.rva;
	s.directories [ LINK_DIRECTORY_NOTES * 2 + 1 ] = DATABASE_ENTRY_SIZE;

}

void code::database_write ( link_state& s, stock::list < uint8_t >& out ) {

	stock::list < stock::list < uint8_t > > streams;
	pdb_writing w;
	uint8_t digest [ SHA256_SIZE ];

	w.s = &s;
	hashes_name ( w.names, stock::text ( ) );

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ )
		modules_take ( w, i );

	pdb_module& linker = w.modules.emplace ( );

	linker.name = stock::text ( DATABASE_LINKER );
	coff_push32 ( linker.symbols, CODEVIEW_VERSION );
	streams.resize ( DATABASE_FIRST_MODULE + w.modules.count ( ) );
	database_info ( streams [ DATABASE_INFO ] );
	database_globals ( w, streams [ DATABASE_GLOBALS ] );
	database_publics ( w, streams [ DATABASE_PUBLICS ] );
	database_program ( w, streams [ DATABASE_PROGRAM ] );
	hashes_write_names ( w.names, streams [ DATABASE_NAMES ] );
	pdb_write_types ( w.types, DATABASE_TYPE_HASHES, streams [ DATABASE_TYPES ], streams [ DATABASE_TYPE_HASHES ] );
	pdb_write_types ( w.ids, DATABASE_ID_HASHES, streams [ DATABASE_IDS ], streams [ DATABASE_ID_HASHES ] );
	streams [ DATABASE_RECORDS ] = stock::move ( w.globals.records );
	image_section_headers ( s, streams [ DATABASE_SECTIONS ] );

	for ( int32_t i = 0; i < w.modules.count ( ); i++ ) {

		stock::list < uint8_t >& stream = streams [ DATABASE_FIRST_MODULE + i ];

		stream = stock::move ( w.modules [ i ].symbols );
		stream.add ( w.modules [ i ].lines.data ( ), w.modules [ i ].lines.count ( ) );
		coff_push32 ( stream, 0 );

	}

	container_write ( streams, out );
	stock::sha256_of ( out.data ( ), out.count ( ), digest );
	database_sign ( s, digest );

	uint8_t* info = out.data ( ) + CONTAINER_FIRST_BLOCK * CONTAINER_BLOCK;

	coff_put32 ( info + 4, coff_get32 ( digest ) );
	stock::bytes_copy ( info + DATABASE_ID_AT, digest, DATABASE_ID_SIZE );

}