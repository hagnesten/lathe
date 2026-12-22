#include "code/compile/link/elf_sections/elf_sections.h"
#include "code/compile/link/layout/layout.h"
#include "code/compile/link/notes/notes.h"

int64_t code::elf_sections_file_at ( const link_state& s, int32_t output ) {

	int64_t at = LINK_SECTION_ALIGN;

	for ( int32_t i = 0; i < output; i++ )
		at = layout_align ( at + s.outputs [ i ].bytes.count ( ), LINK_SECTION_ALIGN );

	return at;

}

void code::elf_sections_loaded ( const link_state& s, stock::list < elf_part >& parts ) {

	const char* names [ LINK_OUT_RELOCATIONS ] = { ".text", ".rodata", ".data", ".pdata", ".tdata", ".fptable" };

	for ( int32_t i = 0; i < LINK_OUT_RELOCATIONS; i++ ) {

		const link_output& one = s.outputs [ i ];
		elf_part made;

		made.name = names [ i ];
		made.flags = ELF_SECTIONS_LOADED | ( one.flags & COFF_EXECUTE ? ELF_SECTIONS_EXECUTE : 0u ) | ( one.flags & COFF_WRITE ? ELF_SECTIONS_WRITE : 0u ) | ( i == LINK_OUT_TLS ? ELF_SECTIONS_THREADS : 0u );
		made.rva = one.rva;
		made.file_at = elf_sections_file_at ( s, i );
		made.size = one.bytes.count ( );
		made.align = 16;

		if ( made.size > 0 )
			parts.push ( made );

		made.name = i == LINK_OUT_TLS ? ".tbss" : ".bss";
		made.kind = ELF_SECTIONS_ZEROED;
		made.rva += made.size;
		made.file_at += made.size;
		made.size = one.virtual_size - made.size;
		made.align = 1;

		if ( made.size > 0 )
			parts.push ( made );

	}

}

void code::elf_sections_dynamic ( const link_output& from, int64_t file_at, const elf_dynamic& linking, stock::list < elf_part >& parts ) {

	const int64_t starts [ 6 ] = { 0, linking.loader_size, linking.names, layout_align ( linking.names + linking.names_size, 8 ), linking.start, from.bytes.count ( ) };
	const char* names [ 5 ] = { ".interp", ".dynexport", ".dynstr", ".relocations", ".dynamic" };
	const uint32_t kinds [ 5 ] = { ELF_SECTIONS_BYTES, ELF_SECTIONS_BYTES, ELF_SECTIONS_NAMES, ELF_SECTIONS_BYTES, ELF_SECTIONS_DYNAMIC };
	uint32_t strings = 0;

	for ( int32_t i = 0; i < 5; i++ ) {

		elf_part made;
		bool dynamic = kinds [ i ] == ELF_SECTIONS_DYNAMIC;

		made.name = names [ i ];
		made.kind = kinds [ i ];
		made.flags = ELF_SECTIONS_LOADED | ( dynamic ? ELF_SECTIONS_WRITE : 0u );
		made.rva = from.rva + starts [ i ];
		made.file_at = file_at + starts [ i ];
		made.size = starts [ i + 1 ] - starts [ i ];
		made.link = dynamic ? strings : 0;
		made.align = dynamic ? 8 : 1;
		made.step = dynamic ? ELF_IMAGE_TAG : 0;

		if ( made.size == 0 )
			continue;

		if ( made.kind == ELF_SECTIONS_NAMES )
			strings = static_cast < uint32_t > ( parts.count ( ) );

		parts.push ( made );

	}

}

void code::elf_sections_symbols ( const link_state& s, const stock::list < elf_part >& parts, bool global, elf_symbols& made ) {

	for ( int32_t i = 0; i < s.inputs.count ( ); i++ ) {

		const link_input& in = *s.inputs [ i ];

		for ( int32_t k = 0; k < in.object.symbols.count ( ); k++ ) {

			const coff_symbol& one = in.object.symbols [ k ];
			int32_t g = in.globals [ k ];
			int32_t piece = one.section > 0 ? in.pieces [ one.section - 1 ] : -1;

			if ( piece < 0 || one.definition || one.name.empty ( ) || ( g >= 0 ) != global || ( g >= 0 && ( s.globals [ g ].input != i || s.globals [ g ].symbol != k ) ) )
				continue;

			int64_t rva = s.pieces [ piece ].rva + one.value;
			int32_t part = 1;

			while ( part + 1 < parts.count ( ) && rva >= parts [ part + 1 ].rva )
				part++;

			if ( parts [ part ].flags & ELF_SECTIONS_THREADS )
				continue;

			coff_push32 ( made.entries, static_cast < uint32_t > ( made.names.count ( ) ) );
			made.entries.push ( static_cast < uint8_t > ( ( global ? ELF_SECTIONS_GLOBAL : 0 ) | ( parts [ part ].flags & ELF_SECTIONS_EXECUTE ? ELF_SECTIONS_FUNCTION : ELF_SECTIONS_OBJECT ) ) );
			made.entries.push ( 0 );
			coff_push16 ( made.entries, static_cast < uint16_t > ( part ) );
			coff_push64 ( made.entries, static_cast < uint64_t > ( rva ) );
			coff_push64 ( made.entries, static_cast < uint64_t > ( s.pieces [ piece ].size - one.value ) );
			made.names.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) + 1 );

		}

	}

}

void code::elf_sections_append ( stock::list < elf_part >& parts, elf_part one, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out ) {

	coff_push_zeros ( out, layout_align ( out.count ( ), one.align ) - out.count ( ) );
	one.file_at = out.count ( );
	one.size = bytes.count ( );
	out.add ( bytes.data ( ), bytes.count ( ) );
	parts.push ( one );

}

void code::elf_sections_write ( const link_state& s, const elf_dynamic& linking, stock::list < uint8_t >& out ) {

	stock::list < elf_part > parts;
	stock::list < link_note > notes;
	stock::list < uint8_t > names;
	elf_symbols symbols;
	elf_part table;
	elf_part strings;

	parts.emplace ( ).kind = 0;
	elf_sections_loaded ( s, parts );
	elf_sections_dynamic ( s.outputs [ LINK_OUT_RELOCATIONS ], elf_sections_file_at ( s, LINK_OUT_RELOCATIONS ), linking, parts );
	coff_push_zeros ( symbols.entries, ELF_SECTIONS_SYMBOL );
	symbols.names.push ( 0 );
	elf_sections_symbols ( s, parts, false, symbols );
	table.info = static_cast < uint32_t > ( symbols.entries.count ( ) / ELF_SECTIONS_SYMBOL );
	elf_sections_symbols ( s, parts, true, symbols );
	notes_gather ( s, notes );

	for ( const link_note& one : notes ) {

		elf_part note;

		note.name = one.name.get ( );
		note.align = 8;
		elf_sections_append ( parts, note, one.bytes, out );

	}

	table.name = ".symtab";
	table.kind = ELF_SECTIONS_SYMBOLS;
	table.link = static_cast < uint32_t > ( parts.count ( ) + 1 );
	table.align = 8;
	table.step = ELF_SECTIONS_SYMBOL;
	elf_sections_append ( parts, table, symbols.entries, out );
	strings.name = ".strtab";
	strings.kind = ELF_SECTIONS_NAMES;
	elf_sections_append ( parts, strings, symbols.names, out );
	strings.name = ".shstrtab";

	stock::list < uint32_t > name_at;

	for ( const elf_part& one : parts ) {

		name_at.push ( static_cast < uint32_t > ( names.count ( ) ) );
		names.add ( reinterpret_cast < const uint8_t* > ( one.name ), stock::length ( one.name ) + 1 );

	}

	name_at.push ( static_cast < uint32_t > ( names.count ( ) ) );
	names.add ( reinterpret_cast < const uint8_t* > ( strings.name ), stock::length ( strings.name ) + 1 );
	elf_sections_append ( parts, strings, names, out );
	coff_push_zeros ( out, layout_align ( out.count ( ), 8 ) - out.count ( ) );
	coff_put64 ( out.data ( ) + ELF_SECTIONS_START_AT, static_cast < uint64_t > ( out.count ( ) ) );
	coff_put16 ( out.data ( ) + ELF_SECTIONS_COUNT_AT, ELF_SECTIONS_HEADER );
	coff_put16 ( out.data ( ) + ELF_SECTIONS_COUNT_AT + 2, static_cast < uint16_t > ( parts.count ( ) ) );
	coff_put16 ( out.data ( ) + ELF_SECTIONS_COUNT_AT + 4, static_cast < uint16_t > ( parts.count ( ) - 1 ) );

	for ( int32_t i = 0; i < parts.count ( ); i++ ) {

		const elf_part& one = parts [ i ];

		coff_push32 ( out, name_at [ i ] );
		coff_push32 ( out, one.kind );
		coff_push64 ( out, one.flags );
		coff_push64 ( out, static_cast < uint64_t > ( one.rva ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.file_at ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.size ) );
		coff_push32 ( out, one.link );
		coff_push32 ( out, one.info );
		coff_push64 ( out, static_cast < uint64_t > ( i > 0 ? one.align : 0 ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.step ) );

	}

}