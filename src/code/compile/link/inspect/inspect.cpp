#include "code/compile/link/inspect/inspect.h"
#include "code/compile/link/coff/coff.h"
#include "code/compile/link/reaches/reaches.h"
#include "stock/memory/bytes/bytes.h"

const uint8_t* code::inspect_at ( const inspect_image& image, const uint8_t* bytes, int64_t size, int64_t rva, int64_t amount ) {

	if ( rva < 0 || amount < 0 )
		return nullptr;

	if ( rva + amount <= image.headers && rva + amount <= size )
		return bytes + rva;

	for ( const inspect_section& one : image.sections ) {

		if ( rva < one.rva || rva + amount > one.rva + one.raw_size )
			continue;

		int64_t at = one.file_at + ( rva - one.rva );

		if ( at + amount > size )
			return nullptr;

		return bytes + at;

	}

	return nullptr;

}

bool code::inspect_text_at ( const inspect_image& image, const uint8_t* bytes, int64_t size, int64_t rva, stock::text& out ) {

	const uint8_t* at = inspect_at ( image, bytes, size, rva, 1 );

	if ( !at )
		return false;

	int64_t length = 0;

	while ( length < 4096 && inspect_at ( image, bytes, size, rva + length, 1 ) && at [ length ] != 0 )
		length++;

	if ( length >= 4096 || !inspect_at ( image, bytes, size, rva + length, 1 ) )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( at ), static_cast < int32_t > ( length ) );

	return true;

}

bool code::inspect_read ( const uint8_t* bytes, int64_t size, inspect_image& out, stock::writer& why ) {

	out = inspect_image ( );

	if ( size < 0x40 || bytes [ 0 ] != 'M' || bytes [ 1 ] != 'Z' ) {

		why.add ( "not an image: no MZ header" );

		return false;

	}

	int64_t pe = coff_get32 ( bytes + 0x3C );

	if ( pe < 0x40 || pe + 24 + 240 > size || coff_get32 ( bytes + pe ) != 0x00004550 ) {

		why.add ( "not an image: no PE header" );

		return false;

	}

	const uint8_t* file = bytes + pe + 4;
	int64_t sections = coff_get16 ( file + 2 );
	int64_t optional_size = coff_get16 ( file + 16 );
	const uint8_t* optional = file + 20;

	out.machine = coff_get16 ( file );
	out.dll = ( coff_get16 ( file + 18 ) & 0x2000 ) != 0;

	if ( coff_get16 ( optional ) != 0x20B || optional_size < 112 ) {

		why.add ( "only PE32+ images are read" );

		return false;

	}

	out.entry = coff_get32 ( optional + 16 );
	out.base = coff_get64 ( optional + 24 );
	out.image_size = coff_get32 ( optional + 56 );
	out.headers = coff_get32 ( optional + 60 );
	out.checksum = coff_get32 ( optional + 64 );
	out.subsystem = coff_get16 ( optional + 68 );
	out.dll_flags = coff_get16 ( optional + 70 );

	int64_t directory_count = coff_get32 ( optional + 108 );

	if ( directory_count > 16 || 112 + directory_count * 8 > optional_size ) {

		why.add ( "the data directories are damaged" );

		return false;

	}

	for ( int32_t d = 0; d < directory_count; d++ ) {

		out.directories [ d * 2 ] = coff_get32 ( optional + 112 + d * 8 );
		out.directories [ d * 2 + 1 ] = coff_get32 ( optional + 116 + d * 8 );

	}

	int64_t table = pe + 24 + optional_size;

	if ( sections > INSPECT_MOST_SECTIONS || table + sections * 40 > size ) {

		why.add ( "the section table is damaged" );

		return false;

	}

	for ( int64_t i = 0; i < sections; i++ ) {

		const uint8_t* header = bytes + table + i * 40;
		inspect_section& one = out.sections.emplace ( );

		one.name = coff_name_text ( header, 8 );
		one.virtual_size = coff_get32 ( header + 8 );
		one.rva = coff_get32 ( header + 12 );
		one.raw_size = coff_get32 ( header + 16 );
		one.file_at = coff_get32 ( header + 20 );
		one.flags = coff_get32 ( header + 36 );

		if ( one.raw_size > 0 && one.file_at + one.raw_size > size ) {

			why.add ( "section " ).add ( one.name ).add ( " runs past the end of the file" );

			return false;

		}

	}

	if ( out.directories [ 1 ] >= 40 ) {

		const uint8_t* directory = inspect_at ( out, bytes, size, out.directories [ 0 ], 40 );

		if ( directory ) {

			int64_t base = coff_get32 ( directory + 16 );
			int64_t functions = coff_get32 ( directory + 20 );
			int64_t names = coff_get32 ( directory + 24 );
			int64_t addresses = coff_get32 ( directory + 28 );
			int64_t pointers = coff_get32 ( directory + 32 );
			int64_t ordinals = coff_get32 ( directory + 36 );

			for ( int64_t n = 0; n < names && n < INSPECT_MOST_NAMES; n++ ) {

				const uint8_t* pointer = inspect_at ( out, bytes, size, pointers + n * 4, 4 );
				const uint8_t* ordinal = inspect_at ( out, bytes, size, ordinals + n * 2, 2 );

				if ( !pointer || !ordinal )
					break;

				int64_t index = coff_get16 ( ordinal );
				const uint8_t* address = index < functions ? inspect_at ( out, bytes, size, addresses + index * 4, 4 ) : nullptr;
				inspect_export& made = out.exports.emplace ( );

				inspect_text_at ( out, bytes, size, coff_get32 ( pointer ), made.name );
				made.ordinal = static_cast < int32_t > ( base + index );
				made.rva = address ? coff_get32 ( address ) : 0;

			}

		}

	}

	if ( out.directories [ 3 ] >= 20 ) {

		for ( int64_t d = 0; d < out.directories [ 3 ] / 20 && d < 4096; d++ ) {

			const uint8_t* descriptor = inspect_at ( out, bytes, size, out.directories [ 2 ] + d * 20, 20 );

			if ( !descriptor || coff_get32 ( descriptor + 12 ) == 0 )
				break;

			stock::text dll;
			int64_t lookup = coff_get32 ( descriptor );
			int64_t slots = coff_get32 ( descriptor + 16 );

			inspect_text_at ( out, bytes, size, coff_get32 ( descriptor + 12 ), dll );

			if ( lookup == 0 )
				lookup = slots;

			for ( int64_t j = 0; j < INSPECT_MOST_NAMES; j++ ) {

				const uint8_t* entry = inspect_at ( out, bytes, size, lookup + j * 8, 8 );

				if ( !entry || coff_get64 ( entry ) == 0 )
					break;

				uint64_t value = coff_get64 ( entry );
				inspect_import& made = out.imports.emplace ( );

				made.dll = dll;
				made.slot = slots + j * 8;

				if ( value & 0x8000000000000000ull )
					made.ordinal = static_cast < int32_t > ( value & 0xFFFF );
				else
					inspect_text_at ( out, bytes, size, static_cast < int64_t > ( value & 0x7FFFFFFF ) + 2, made.name );

			}

		}

	}

	if ( out.directories [ 11 ] > 0 ) {

		int64_t at = out.directories [ 10 ];
		int64_t end = at + out.directories [ 11 ];

		while ( at + 8 <= end ) {

			const uint8_t* block = inspect_at ( out, bytes, size, at, 8 );

			if ( !block )
				break;

			int64_t page = coff_get32 ( block );
			int64_t block_size = coff_get32 ( block + 4 );

			if ( block_size < 8 || at + block_size > end )
				break;

			for ( int64_t e = 8; e + 2 <= block_size; e += 2 ) {

				const uint8_t* entry = inspect_at ( out, bytes, size, at + e, 2 );

				if ( entry && ( coff_get16 ( entry ) >> 12 ) == 10 )
					out.relocations.push ( page + ( coff_get16 ( entry ) & 0xFFF ) );

			}

			at += block_size;

		}

	}

	out.functions = static_cast < int32_t > ( out.directories [ 7 ] / ( out.machine == COFF_MACHINE_ARM64 ? REACHES_ARM_ENTRY : REACHES_X64_ENTRY ) );

	return true;

}

int64_t code::inspect_export_rva ( const inspect_image& image, const char* name ) {

	for ( const inspect_export& one : image.exports )
		if ( one.name == name )
			return one.rva;

	return -1;

}

void code::inspect_describe ( const inspect_image& image, stock::writer& out ) {

	out.add ( image.dll ? "dll" : "executable" ).add ( " base 0x" ).hex ( image.base, 16 ).add ( " entry 0x" ).hex ( static_cast < uint64_t > ( image.entry ), 8 ).add ( " size 0x" ).hex ( static_cast < uint64_t > ( image.image_size ), 8 ).letter ( '\n' );

	for ( const inspect_section& one : image.sections )
		out.add ( "  section " ).add ( one.name ).add ( " at 0x" ).hex ( static_cast < uint64_t > ( one.rva ), 8 ).add ( " size 0x" ).hex ( static_cast < uint64_t > ( one.virtual_size ), 8 ).add ( " file 0x" ).hex ( static_cast < uint64_t > ( one.raw_size ), 8 ).letter ( '\n' );

	for ( const inspect_export& one : image.exports )
		out.add ( "  export " ).add ( one.name ).add ( " @" ).number ( one.ordinal ).add ( " at 0x" ).hex ( static_cast < uint64_t > ( one.rva ), 8 ).letter ( '\n' );

	for ( const inspect_import& one : image.imports ) {

		out.add ( "  import " ).add ( one.dll ).letter ( '!' );

		if ( one.ordinal >= 0 )
			out.letter ( '#' ).number ( one.ordinal );
		else
			out.add ( one.name );

		out.letter ( '\n' );

	}

	out.add ( "  " ).number ( image.relocations.count ( ) ).add ( " base relocations, " ).number ( image.functions ).add ( " unwind entries\n" );

}