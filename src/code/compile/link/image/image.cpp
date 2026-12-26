#include "code/compile/link/image/image.h"
#include "code/compile/link/reaches/reaches.h"
#include "code/compile/link/layout/layout.h"
#include "stock/memory/bytes/bytes.h"

void code::image_dos_header ( stock::list < uint8_t >& out ) {

	const uint8_t stub [ 14 ] = { 0x0E, 0x1F, 0xBA, 0x0E, 0x00, 0xB4, 0x09, 0xCD, 0x21, 0xB8, 0x01, 0x4C, 0xCD, 0x21 };
	const char* words = "This program cannot be run in DOS mode.\r\r\n$";

	out.clear ( );
	coff_push_zeros ( out, IMAGE_DOS_SIZE );
	out [ 0 ] = 'M';
	out [ 1 ] = 'Z';
	coff_put16 ( out.data ( ) + 2, 0x90 );
	coff_put16 ( out.data ( ) + 4, 3 );
	coff_put16 ( out.data ( ) + 8, 4 );
	coff_put16 ( out.data ( ) + 12, 0xFFFF );
	coff_put16 ( out.data ( ) + 16, 0xB8 );
	coff_put16 ( out.data ( ) + 24, 0x40 );
	coff_put32 ( out.data ( ) + 0x3C, IMAGE_DOS_SIZE );
	stock::bytes_copy ( out.data ( ) + 0x40, stub, 14 );
	stock::bytes_copy ( out.data ( ) + 0x4E, words, stock::length ( words ) );

}

uint32_t code::image_checksum ( const uint8_t* bytes, int64_t size, int64_t field ) {

	uint64_t sum = 0;

	for ( int64_t i = 0; i + 1 < size; i += 2 ) {

		if ( i == field || i == field + 2 )
			continue;

		sum += static_cast < uint64_t > ( bytes [ i ] ) | static_cast < uint64_t > ( bytes [ i + 1 ] ) << 8;
		sum = ( sum & 0xFFFF ) + ( sum >> 16 );

	}

	if ( size & 1 ) {

		sum += bytes [ size - 1 ];
		sum = ( sum & 0xFFFF ) + ( sum >> 16 );

	}

	sum = ( sum & 0xFFFF ) + ( sum >> 16 );

	return static_cast < uint32_t > ( sum + static_cast < uint64_t > ( size ) );

}

uint32_t code::image_checksum_of ( const uint8_t* bytes, int64_t size ) {

	if ( size < 0x40 )
		return 0;

	int64_t field = coff_get32 ( bytes + 0x3C ) + 24 + IMAGE_CHECKSUM_FIELD;

	if ( field + 4 > size )
		return 0;

	return image_checksum ( bytes, size, field );

}

bool code::image_holds ( const link_state& s, int32_t output ) {

	const link_output& one = s.outputs [ output ];

	return output == LINK_OUT_RELOCATIONS ? !one.bytes.empty ( ) : !one.pieces.empty ( );

}

void code::image_section_headers ( const link_state& s, stock::list < uint8_t >& out ) {

	int64_t file_at = s.headers;

	for ( int32_t o = 0; o < LINK_OUT_COUNT; o++ ) {

		const link_output& one = s.outputs [ o ];
		int64_t at = out.count ( );

		if ( !image_holds ( s, o ) )
			continue;

		coff_push_zeros ( out, 40 );
		stock::bytes_copy ( out.data ( ) + at, one.name.get ( ), one.name.size ( ) );
		coff_put32 ( out.data ( ) + at + 8, static_cast < uint32_t > ( one.virtual_size ) );
		coff_put32 ( out.data ( ) + at + 12, static_cast < uint32_t > ( one.rva ) );
		coff_put32 ( out.data ( ) + at + 16, static_cast < uint32_t > ( one.raw_size ) );
		coff_put32 ( out.data ( ) + at + 20, static_cast < uint32_t > ( one.raw_size > 0 ? file_at : 0 ) );
		coff_put32 ( out.data ( ) + at + 36, one.flags );
		file_at += one.raw_size;

	}

}

void code::image_write ( const link_state& s, stock::list < uint8_t >& out ) {

	stock::list < int32_t > present;
	int64_t code_size = 0;
	int64_t data_size = 0;
	int64_t code_base = 0;

	for ( int32_t o = 0; o < LINK_OUT_COUNT; o++ ) {

		const link_output& one = s.outputs [ o ];

		if ( !image_holds ( s, o ) )
			continue;

		present.push ( o );

		if ( o == LINK_OUT_TEXT ) {

			code_size += one.raw_size;
			code_base = one.rva;

		} else {

			data_size += one.raw_size;

		}

	}

	image_dos_header ( out );
	coff_push32 ( out, 0x00004550 );
	coff_push16 ( out, reaches_machine_of ( s.options.processor ) );
	coff_push16 ( out, static_cast < uint16_t > ( present.count ( ) ) );
	coff_push32 ( out, 0 );
	coff_push32 ( out, 0 );
	coff_push32 ( out, 0 );
	coff_push16 ( out, IMAGE_OPTIONAL_SIZE );

	uint16_t characteristics = IMAGE_EXECUTABLE | IMAGE_LARGE_ADDRESSES;

	if ( s.options.kind == link_kind::DLL )
		characteristics |= IMAGE_IS_DLL;

	if ( !s.options.dynamic_base )
		characteristics |= IMAGE_RELOCATIONS_STRIPPED;

	coff_push16 ( out, characteristics );

	int64_t optional = out.count ( );
	uint16_t dll_flags = IMAGE_NX_COMPATIBLE;

	if ( s.options.dynamic_base )
		dll_flags |= IMAGE_DYNAMIC_BASE | ( s.options.high_entropy ? IMAGE_HIGH_ENTROPY : 0 );

	if ( s.options.kind == link_kind::EXECUTABLE )
		dll_flags |= IMAGE_TERMINAL_SERVER_AWARE;

	coff_push16 ( out, 0x20B );
	out.push ( 14 );
	out.push ( 0 );
	coff_push32 ( out, static_cast < uint32_t > ( code_size ) );
	coff_push32 ( out, static_cast < uint32_t > ( data_size ) );
	coff_push32 ( out, 0 );
	coff_push32 ( out, static_cast < uint32_t > ( s.entry ) );
	coff_push32 ( out, static_cast < uint32_t > ( code_base ) );
	coff_push64 ( out, s.base );
	coff_push32 ( out, LINK_SECTION_ALIGN );
	coff_push32 ( out, LINK_FILE_ALIGN );
	coff_push16 ( out, 6 );
	coff_push16 ( out, 0 );
	coff_push16 ( out, 0 );
	coff_push16 ( out, 0 );
	coff_push16 ( out, 6 );
	coff_push16 ( out, 0 );
	coff_push32 ( out, 0 );
	coff_push32 ( out, static_cast < uint32_t > ( s.image_size ) );
	coff_push32 ( out, static_cast < uint32_t > ( s.headers ) );
	coff_push32 ( out, 0 );
	coff_push16 ( out, s.options.kind == link_kind::DLL ? LINK_SUBSYSTEM_WINDOWS : s.options.subsystem );
	coff_push16 ( out, dll_flags );
	coff_push64 ( out, s.options.stack_reserve );
	coff_push64 ( out, s.options.stack_commit );
	coff_push64 ( out, 1048576 );
	coff_push64 ( out, 4096 );
	coff_push32 ( out, 0 );
	coff_push32 ( out, LINK_DIRECTORY_COUNT );

	for ( int32_t d = 0; d < LINK_DIRECTORY_COUNT; d++ ) {

		coff_push32 ( out, static_cast < uint32_t > ( s.directories [ d * 2 ] ) );
		coff_push32 ( out, static_cast < uint32_t > ( s.directories [ d * 2 + 1 ] ) );

	}

	image_section_headers ( s, out );

	coff_push_zeros ( out, s.headers - out.count ( ) );

	for ( int32_t o : present ) {

		const link_output& one = s.outputs [ o ];

		out.add ( one.bytes.data ( ), one.bytes.count ( ) );
		coff_push_zeros ( out, one.raw_size - one.bytes.count ( ) );

	}

	coff_put32 ( out.data ( ) + optional + IMAGE_CHECKSUM_FIELD, image_checksum ( out.data ( ), out.count ( ), optional + IMAGE_CHECKSUM_FIELD ) );

}