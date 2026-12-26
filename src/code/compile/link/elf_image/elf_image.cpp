#include "code/compile/link/elf_image/elf_image.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/elf_sections/elf_sections.h"
#include "code/compile/link/layout/layout.h"
#include "code/compile/link/unwinding/unwinding.h"

int64_t code::elf_image_thread_align ( const link_state& s ) {

	int32_t align = 1;

	for ( int32_t p : s.outputs [ LINK_OUT_TLS ].pieces )
		align = s.pieces [ p ].align > align ? s.pieces [ p ].align : align;

	return align;

}

int64_t code::elf_image_thread_offset ( const link_state& s, int64_t rva ) {

	const link_output& threads = s.outputs [ LINK_OUT_TLS ];

	if ( s.options.processor == os::processor_kind::ARM64 )
		return rva - threads.rva + layout_align ( ELF_IMAGE_THREAD_HEAD, elf_image_thread_align ( s ) );

	return rva - threads.rva - layout_align ( threads.virtual_size, elf_image_thread_align ( s ) );

}

uint32_t code::elf_image_hash ( const stock::text& name ) {

	uint32_t hash = 0;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		hash = ( hash << 4 ) + static_cast < uint8_t > ( name [ i ] );

		uint32_t high = hash & 0xF0000000u;

		hash = ( hash ^ high >> 24 ) & ~high;

	}

	return hash;

}

int64_t code::elf_image_symbols ( link_state& s, stock::list < uint8_t >& names ) {

	stock::list < uint8_t >& out = s.outputs [ LINK_OUT_RELOCATIONS ].bytes;
	int64_t start = s.outputs [ LINK_OUT_RELOCATIONS ].rva + out.count ( );

	names.push ( 0 );
	coff_push_zeros ( out, ELF_IMAGE_SYMBOL );

	for ( const link_export& one : s.exports ) {

		int64_t rva = 0;
		bool absolute = false;

		layout_global_address ( s, one.global, rva, absolute, 0 );
		coff_push32 ( out, static_cast < uint32_t > ( names.count ( ) ) );
		coff_push32 ( out, one.data ? ELF_IMAGE_EXPORTED_DATA : ELF_IMAGE_EXPORTED_CODE );
		coff_push64 ( out, static_cast < uint64_t > ( rva ) );
		coff_push64 ( out, 0 );
		names.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) + 1 );

	}

	for ( const link_import& one : s.imports ) {

		coff_push32 ( out, static_cast < uint32_t > ( names.count ( ) ) );
		coff_push32 ( out, one.thread ? ELF_IMAGE_IMPORTED_THREAD : one.code ? ELF_IMAGE_IMPORTED : ELF_IMAGE_IMPORTED_DATA );
		coff_push_zeros ( out, 16 );
		names.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) + 1 );

	}

	return start;

}

int64_t code::elf_image_hashes ( link_state& s ) {

	stock::list < uint8_t >& out = s.outputs [ LINK_OUT_RELOCATIONS ].bytes;
	int64_t start = s.outputs [ LINK_OUT_RELOCATIONS ].rva + out.count ( );
	uint32_t buckets = static_cast < uint32_t > ( s.exports.count ( ) ) | 1u;
	stock::list < uint32_t > firsts;
	stock::list < uint32_t > following;

	firsts.fill ( static_cast < int32_t > ( buckets ), 0 );
	following.push ( 0 );

	for ( int32_t i = 0; i < s.exports.count ( ); i++ ) {

		uint32_t& first = firsts [ static_cast < int32_t > ( elf_image_hash ( s.exports [ i ].name ) % buckets ) ];

		following.push ( first );
		first = static_cast < uint32_t > ( i + 1 );

	}

	for ( int32_t i = 0; i < s.imports.count ( ); i++ )
		following.push ( 0 );

	coff_push32 ( out, buckets );
	coff_push32 ( out, static_cast < uint32_t > ( following.count ( ) ) );

	for ( uint32_t one : firsts )
		coff_push32 ( out, one );

	for ( uint32_t one : following )
		coff_push32 ( out, one );

	return start;

}

void code::elf_image_tag ( stock::list < uint8_t >& out, int64_t tag, int64_t value ) {

	coff_push64 ( out, static_cast < uint64_t > ( tag ) );
	coff_push64 ( out, static_cast < uint64_t > ( value ) );

}

code::elf_dynamic code::elf_image_dynamic ( link_state& s ) {

	link_output& out = s.outputs [ LINK_OUT_RELOCATIONS ];
	bool library = s.options.kind == link_kind::DLL;
	const reaches_kinds& kinds = reaches_kinds_of ( reaches_machine_of ( s.options.processor ) );
	int32_t loader_size = stock::length ( kinds.loader ) + 1;
	stock::list < uint8_t > names;

	out.flags |= COFF_WRITE;

	if ( !library )
		out.bytes.add ( reinterpret_cast < const uint8_t* > ( kinds.loader ), loader_size );

	coff_push_zeros ( out.bytes, layout_align ( out.bytes.count ( ), 8 ) - out.bytes.count ( ) );

	int64_t symbols = elf_image_symbols ( s, names );
	int64_t hashes = elf_image_hashes ( s );
	int64_t names_at = out.rva + out.bytes.count ( );
	stock::list < int64_t > needed;

	for ( const link_library& one : s.libraries ) {

		needed.push ( names.count ( ) );
		names.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) + 1 );

	}

	out.bytes.add ( names.data ( ), names.count ( ) );
	coff_push_zeros ( out.bytes, layout_align ( out.bytes.count ( ), 8 ) - out.bytes.count ( ) );

	int64_t relocations = out.rva + out.bytes.count ( );

	for ( int64_t place : s.fixups ) {

		coff_push64 ( out.bytes, static_cast < uint64_t > ( place ) );
		coff_push64 ( out.bytes, kinds.moved );
		coff_push64 ( out.bytes, coff_get64 ( layout_bytes_at ( s, place, 8 ) ) );

	}

	for ( int32_t i = 0; i < s.imports.count ( ); i++ ) {

		uint64_t symbol = static_cast < uint64_t > ( 1 + s.exports.count ( ) + i );

		coff_push64 ( out.bytes, static_cast < uint64_t > ( s.pieces [ s.made [ LINK_MADE_ADDRESSES ] ].rva + s.imports [ i ].slot ) );
		coff_push64 ( out.bytes, symbol << 32 | ( s.imports [ i ].thread ? kinds.filled_thread : kinds.filled ) );
		coff_push64 ( out.bytes, 0 );

	}

	for ( const link_filled& one : s.filled ) {

		coff_push64 ( out.bytes, static_cast < uint64_t > ( one.place ) );
		coff_push64 ( out.bytes, static_cast < uint64_t > ( 1 + s.exports.count ( ) + one.import ) << 32 | kinds.filled_address );
		coff_push64 ( out.bytes, static_cast < uint64_t > ( one.added ) );

	}

	int64_t start = out.bytes.count ( );

	for ( int64_t one : needed )
		elf_image_tag ( out.bytes, ELF_IMAGE_TAG_NEEDED, one );

	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_HASHES, hashes );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_NAMES, names_at );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_NAMES_SIZE, names.count ( ) );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_SYMBOLS, symbols );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_SYMBOL_SIZE, ELF_IMAGE_SYMBOL );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_RELOCATIONS, relocations );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_RELOCATIONS_SIZE, out.rva + start - relocations );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_RELOCATION_SIZE, ELF_IMAGE_RELOCATION );
	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_RELATIVES, s.fixups.count ( ) );

	if ( library && s.entry != 0 )
		elf_image_tag ( out.bytes, ELF_IMAGE_TAG_BEGIN, s.entry );

	if ( library && s.end != 0 )
		elf_image_tag ( out.bytes, ELF_IMAGE_TAG_END, s.end );

	if ( !library )
		elf_image_tag ( out.bytes, ELF_IMAGE_TAG_DEBUGGER, 0 );

	elf_image_tag ( out.bytes, ELF_IMAGE_TAG_FLAGS, library ? ELF_IMAGE_LIBRARY_NOW : ELF_IMAGE_PROGRAM_NOW );
	elf_image_tag ( out.bytes, 0, 0 );
	out.virtual_size = out.bytes.count ( );
	s.image_size = layout_align ( out.rva + out.virtual_size, layout_page ( s ) );

	return { library ? 0 : static_cast < int64_t > ( loader_size ), names_at - out.rva, names.count ( ), start };

}

void code::elf_image_write ( link_state& s, stock::list < uint8_t >& out ) {

	elf_dynamic linking = elf_image_dynamic ( s );
	bool library = s.options.kind == link_kind::DLL;
	stock::list < elf_segment > segments;
	stock::list < const link_output* > present;
	const link_output& threads = s.outputs [ LINK_OUT_TLS ];
	const link_output& read_only = s.outputs [ LINK_OUT_READ_ONLY ];
	const link_output& dynamic = s.outputs [ LINK_OUT_RELOCATIONS ];
	int64_t file_at = LINK_SECTION_ALIGN;
	elf_segment headers;

	headers.filled = LINK_SECTION_ALIGN;
	headers.size = LINK_SECTION_ALIGN;
	headers.align = layout_page ( s );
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
		made.align = layout_page ( s );
		segments.push ( made );
		present.push ( &one );

		if ( &one == &read_only ) {

			made.kind = ELF_IMAGE_SEALED;
			made.rights = ELF_IMAGE_READ;
			made.size = layout_align ( made.rva + made.size, layout_page ( s ) ) - made.rva;
			segments.push ( made );

		}

		if ( &one == &threads ) {

			made.kind = ELF_IMAGE_THREADS;
			made.rights = ELF_IMAGE_READ;
			made.align = elf_image_thread_align ( s );
			segments.push ( made );

		}

		if ( &one == &dynamic && !library ) {

			elf_segment loader = made;

			loader.kind = ELF_IMAGE_INTERPRETER;
			loader.rights = ELF_IMAGE_READ;
			loader.filled = linking.loader_size;
			loader.size = loader.filled;
			loader.align = 1;
			segments.insert ( 0, loader );

		}

		if ( &one == &dynamic ) {

			made.kind = ELF_IMAGE_DYNAMIC;
			made.filled = one.bytes.count ( ) - linking.start;
			made.size = made.filled;
			made.file_at += linking.start;
			made.rva += linking.start;
			made.align = 8;
			segments.push ( made );

		}

		file_at = layout_align ( file_at + one.bytes.count ( ), LINK_SECTION_ALIGN );

	}

	elf_segment stack;
	elf_segment table;

	if ( s.made [ LINK_MADE_FRAMES_TABLE ] >= 0 ) {

		const link_piece& frames = s.pieces [ s.made [ LINK_MADE_FRAMES_TABLE ] ];
		elf_segment& made = segments.emplace ( );

		made.kind = UNWINDING_SEGMENT;
		made.rva = frames.rva;
		made.file_at = elf_sections_file_at ( s, LINK_OUT_READ_ONLY ) + frames.rva - read_only.rva;
		made.filled = frames.size;
		made.size = frames.size;
		made.align = 4;

	}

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
	coff_push16 ( out, reaches_elf_machine ( reaches_machine_of ( s.options.processor ) ) );
	coff_push32 ( out, 1 );
	coff_push64 ( out, static_cast < uint64_t > ( library ? 0 : s.entry ) );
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

	if ( s.options.debug )
		elf_sections_write ( s, linking, out );

}