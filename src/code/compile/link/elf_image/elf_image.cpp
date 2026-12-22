#include "code/compile/link/elf_image/elf_image.h"
#include "code/compile/link/layout/layout.h"

int64_t code::elf_image_thread_align ( const link_state& s ) {

	int32_t align = 1;

	for ( int32_t p : s.outputs [ LINK_OUT_TLS ].pieces )
		align = s.pieces [ p ].align > align ? s.pieces [ p ].align : align;

	return align;

}

int64_t code::elf_image_thread_offset ( const link_state& s, int64_t rva ) {

	const link_output& threads = s.outputs [ LINK_OUT_TLS ];

	return rva - threads.rva - layout_align ( threads.virtual_size, elf_image_thread_align ( s ) );

}
void code::elf_image_dynamic ( link_state& s ) {

	link_output& out = s.outputs [ LINK_OUT_RELOCATIONS ];

	out.flags |= COFF_WRITE;
	out.bytes.add ( reinterpret_cast < const uint8_t* > ( ELF_IMAGE_LOADER ), sizeof ( ELF_IMAGE_LOADER ) );
	coff_push_zeros ( out.bytes, layout_align ( out.bytes.count ( ), 8 ) - out.bytes.count ( ) );

	int64_t symbols = out.rva + out.bytes.count ( );

	coff_push_zeros ( out.bytes, ELF_IMAGE_SYMBOL + ELF_IMAGE_NAMES );
	coff_push32 ( out.bytes, 1 );
	coff_push32 ( out.bytes, 1 );
	coff_push_zeros ( out.bytes, 8 );

	int64_t relocations = out.rva + out.bytes.count ( );

	for ( int64_t place : s.fixups ) {

		coff_push64 ( out.bytes, static_cast < uint64_t > ( place ) );
		coff_push64 ( out.bytes, ELF_IMAGE_RELATIVE );
		coff_push64 ( out.bytes, coff_get64 ( layout_bytes_at ( s, place, 8 ) ) );

	}

	int64_t size = out.rva + out.bytes.count ( ) - relocations;
	const int64_t tags [ ELF_IMAGE_TAGS ] [ 2 ] = {
		{ ELF_IMAGE_TAG_HASHES, symbols + ELF_IMAGE_SYMBOL + ELF_IMAGE_NAMES },
		{ ELF_IMAGE_TAG_NAMES, symbols + ELF_IMAGE_SYMBOL },
		{ ELF_IMAGE_TAG_NAMES_SIZE, 1 },
		{ ELF_IMAGE_TAG_SYMBOLS, symbols },
		{ ELF_IMAGE_TAG_SYMBOL_SIZE, ELF_IMAGE_SYMBOL },
		{ ELF_IMAGE_TAG_RELOCATIONS, relocations },
		{ ELF_IMAGE_TAG_RELOCATIONS_SIZE, size },
		{ ELF_IMAGE_TAG_RELOCATION_SIZE, ELF_IMAGE_RELOCATION },
		{ ELF_IMAGE_TAG_RELATIVES, s.fixups.count ( ) },
		{ ELF_IMAGE_TAG_DEBUGGER, 0 },
		{ ELF_IMAGE_TAG_FLAGS, ELF_IMAGE_PROGRAM_NOW },
		{ 0, 0 }
	};

	for ( const int64_t ( &tag ) [ 2 ] : tags ) {

		coff_push64 ( out.bytes, static_cast < uint64_t > ( tag [ 0 ] ) );
		coff_push64 ( out.bytes, static_cast < uint64_t > ( tag [ 1 ] ) );

	}

	out.virtual_size = out.bytes.count ( );
	s.image_size = layout_align ( out.rva + out.virtual_size, LINK_SECTION_ALIGN );

}

void code::elf_image_write ( link_state& s, stock::list < uint8_t >& out ) {

	elf_image_dynamic ( s );

	stock::list < elf_segment > segments;
	stock::list < const link_output* > present;
	const link_output& threads = s.outputs [ LINK_OUT_TLS ];
	const link_output& read_only = s.outputs [ LINK_OUT_READ_ONLY ];
	const link_output& dynamic = s.outputs [ LINK_OUT_RELOCATIONS ];
	int64_t file_at = LINK_SECTION_ALIGN;
	elf_segment headers;

	headers.filled = LINK_SECTION_ALIGN;
	headers.size = LINK_SECTION_ALIGN;
	segments.push ( headers );

	for ( const link_output& one : s.outputs ) {

		if ( one.virtual_size == 0 )
			continue;

		elf_segment made;

		made.rights |= ( one.flags & COFF_EXECUTE ? ELF_IMAGE_EXECUTE : 0u ) | ( ( one.flags & COFF_WRITE ) || &one == &read_only ? ELF_IMAGE_WRITE : 0u );
		made.file_at = file_at;
		made.rva = one.rva;
		made.filled = one.bytes.count ( );
		made.size = one.virtual_size;
		segments.push ( made );
		present.push ( &one );

		if ( &one == &read_only ) {

			made.kind = ELF_IMAGE_SEALED;
			made.rights = ELF_IMAGE_READ;
			made.size = layout_align ( made.size, LINK_SECTION_ALIGN );
			segments.push ( made );

		}

		if ( &one == &threads ) {

			made.kind = ELF_IMAGE_THREADS;
			made.rights = ELF_IMAGE_READ;
			made.align = elf_image_thread_align ( s );
			segments.push ( made );

		}

		if ( &one == &dynamic ) {

			elf_segment loader = made;

			loader.kind = ELF_IMAGE_INTERPRETER;
			loader.rights = ELF_IMAGE_READ;
			loader.filled = sizeof ( ELF_IMAGE_LOADER );
			loader.size = loader.filled;
			loader.align = 1;
			segments.insert ( 0, loader );
			made.kind = ELF_IMAGE_DYNAMIC;
			made.filled = ELF_IMAGE_TAGS * ELF_IMAGE_TAG;
			made.size = made.filled;
			made.file_at += one.bytes.count ( ) - made.filled;
			made.rva += one.bytes.count ( ) - made.filled;
			made.align = 8;
			segments.push ( made );

		}

		file_at = layout_align ( file_at + one.bytes.count ( ), LINK_SECTION_ALIGN );

	}

	elf_segment stack;
	elf_segment table;

	stack.kind = ELF_IMAGE_STACK;
	stack.rights = ELF_IMAGE_READ | ELF_IMAGE_WRITE;
	stack.align = 16;
	segments.push ( stack );
	table.kind = ELF_IMAGE_HEADERS;
	table.file_at = ELF_IMAGE_HEADER;
	table.rva = ELF_IMAGE_HEADER;
	table.filled = ( segments.count ( ) + 1 ) * ELF_IMAGE_SEGMENT;
	table.size = table.filled;
	table.align = 8;
	segments.insert ( 0, table );

	const uint8_t start [ 16 ] = { 0x7F, 'E', 'L', 'F', 2, 1, 1 };

	out.clear ( );
	out.add ( start, 16 );
	coff_push16 ( out, ELF_IMAGE_MOVABLE );
	coff_push16 ( out, ELF_IMAGE_AMD64 );
	coff_push32 ( out, 1 );
	coff_push64 ( out, static_cast < uint64_t > ( s.entry ) );
	coff_push64 ( out, ELF_IMAGE_HEADER );
	coff_push64 ( out, 0 );
	coff_push32 ( out, 0 );
	coff_push16 ( out, ELF_IMAGE_HEADER );
	coff_push16 ( out, ELF_IMAGE_SEGMENT );
	coff_push16 ( out, static_cast < uint16_t > ( segments.count ( ) ) );
	coff_push16 ( out, 0 );
	coff_push16 ( out, 0 );
	coff_push16 ( out, 0 );

	for ( const elf_segment& one : segments ) {

		coff_push32 ( out, one.kind );
		coff_push32 ( out, one.rights );
		coff_push64 ( out, static_cast < uint64_t > ( one.file_at ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.rva ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.rva ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.filled ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.size ) );
		coff_push64 ( out, static_cast < uint64_t > ( one.align ) );

	}

	for ( const link_output* one : present ) {

		coff_push_zeros ( out, layout_align ( out.count ( ), LINK_SECTION_ALIGN ) - out.count ( ) );
		out.add ( one->bytes.data ( ), one->bytes.count ( ) );

	}

}