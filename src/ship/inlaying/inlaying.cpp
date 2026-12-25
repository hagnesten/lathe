#include "ship/inlaying/inlaying.h"
#include "os/files/files/files.h"
#include "os/process/inside/inside.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool ship::inlay_file ( const stock::text& program, const stock::text& module, stock::text& why ) {

	stock::list < uint8_t > into;
	stock::list < uint8_t > from;

	if ( os::file_load ( program, into ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( program ).take ( );

		return false;

	}

	if ( os::file_load ( module, from ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( module ).take ( );

		return false;

	}

	if ( !inlay_program ( into, from, why ) )
		return false;

	if ( os::file_replace ( program, into ) != os::file_error::NONE || os::file_make_runnable ( program ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( program ).take ( );

		return false;

	}

	return true;

}

bool ship::inlay_program ( stock::list < uint8_t >& program, const stock::list < uint8_t >& module, stock::text& why ) {

	if ( program.count ( ) > 4 && program [ 0 ] == 0x7F && program [ 1 ] == 'E' && program [ 2 ] == 'L' && program [ 3 ] == 'F' )
		return inlay_linux ( program, module, why );

	return inlay_windows ( program, module, why );

}

bool ship::inlay_linux ( stock::list < uint8_t >& program, const stock::list < uint8_t >& module, stock::text& why ) {

	os::inside_mark mark;

	if ( module.count ( ) < 64 || module [ 0 ] != 0x7F || module [ 1 ] != 'E' || module [ 2 ] != 'L' || module [ 3 ] != 'F' ) {

		why = stock::text ( "the game's code is not a Linux library" );

		return false;

	}

	if ( os::inside_read ( program.data ( ), program.count ( ), mark ) )
		program.cut ( static_cast < int32_t > ( mark.offset ) );

	mark = os::inside_mark ( );
	mark.offset = ( program.count ( ) + INSIDE_ALIGN - 1 ) / INSIDE_ALIGN * INSIDE_ALIGN;
	mark.size = module.count ( );

	if ( mark.offset + mark.size + static_cast < int64_t > ( sizeof ( mark ) ) > FILES_LOAD_MOST ) {

		why = stock::text ( "the program would be too large" );

		return false;

	}

	program.resize ( static_cast < int32_t > ( mark.offset ) );
	program.add ( module.data ( ), module.count ( ) );
	program.add ( reinterpret_cast < const uint8_t* > ( &mark ), static_cast < int32_t > ( sizeof ( mark ) ) );

	return true;

}

bool ship::inlay_windows ( stock::list < uint8_t >& program, const stock::list < uint8_t >& module, stock::text& why ) {

	pe_layout into;
	pe_layout from;

	if ( !stamping_layout ( program, into ) || !stamping_layout ( module, from ) ) {

		why = stock::text ( "the program or the game's code is not a 64-bit Windows file" );

		return false;

	}

	if ( !inlay_joins ( program, into, module, from, why ) )
		return false;

	stock::list < uint8_t > moved = module;
	stock::list < uint8_t > blocks;
	inlay_range known = inlay_directory ( program, into, INLAY_RELOCATIONS );
	inlay_range names = inlay_directory ( module, from, INLAY_EXPORTS );
	uint32_t shift = inlay_end ( program, into ) - inlay_section_at ( module, from, 0 ).address;
	uint64_t base = inlay_read64 ( program, into.optional + 24 );
	uint32_t known_at = 0;

	if ( !inlay_relocate ( moved, from, shift, base + shift - inlay_read64 ( module, from.optional + 24 ), blocks ) ) {

		why = stock::text ( "the places in the game's code that hold addresses cannot be read" );

		return false;

	}

	if ( !inlay_exports ( moved, from, shift ) ) {

		why = stock::text ( "the names the game's code exports cannot be read" );

		return false;

	}

	if ( !blocks.empty ( ) && ( !stamping_offset ( program, into, known.address, known_at ) || static_cast < int64_t > ( known_at ) + known.size > program.count ( ) ) ) {

		why = stock::text ( "the program always loads at one address" );

		return false;

	}

	for ( uint32_t i = 0; i < from.sections; i++ ) {

		uint32_t at = from.table + i * STAMPING_SECTION_BYTES;
		inlay_section one = inlay_section_at ( moved, from, i );
		const uint8_t* bytes = moved.data ( ) + one.raw;

		one.address += shift;
		inlay_append ( program, into, moved.data ( ) + at, one, bytes, stamping_read32 ( moved, at + 36 ) );

	}

	stamping_put32 ( program, into.optional + 112 + INLAY_EXPORTS * 8, names.address + shift );
	stamping_put32 ( program, into.optional + 116 + INLAY_EXPORTS * 8, names.size );

	if ( !blocks.empty ( ) ) {

		stock::list < uint8_t > whole;
		inlay_section one;

		whole.add ( program.data ( ) + known_at, static_cast < int32_t > ( known.size ) );
		whole.add ( blocks.data ( ), blocks.count ( ) );
		one.address = inlay_end ( program, into );
		one.virtual_size = static_cast < uint32_t > ( whole.count ( ) );
		one.raw_size = one.virtual_size;
		inlay_append ( program, into, reinterpret_cast < const uint8_t* > ( INLAY_RELOCATION_SECTION ), one, whole.data ( ), INLAY_RELOCATION_FLAGS );
		stamping_put32 ( program, into.optional + 112 + INLAY_RELOCATIONS * 8, one.address );
		stamping_put32 ( program, into.optional + 116 + INLAY_RELOCATIONS * 8, one.virtual_size );

	}

	stamping_put32 ( program, into.optional + 56, inlay_end ( program, into ) );
	stamping_put32 ( program, into.optional + 64, 0 );

	return true;

}

bool ship::inlay_joins ( const stock::list < uint8_t >& program, const pe_layout& into, const stock::list < uint8_t >& module, const pe_layout& from, stock::text& why ) {

	why = stock::text ( );

	if ( stamping_read32 ( program, into.optional + 108 ) < INLAY_DIRECTORIES || stamping_read32 ( module, from.optional + 108 ) < INLAY_DIRECTORIES )
		why = stock::text ( "the program or the game's code lists too few tables" );
	else if ( from.sections == 0 || into.section_align != from.section_align )
		why = stock::text ( "the game's code is laid out for other pages than the program" );
	else if ( inlay_directory ( program, into, INLAY_EXPORTS ).size > 0 )
		why = stock::text ( "the program already holds a game's code" );
	else if ( inlay_directory ( module, from, INLAY_EXPORTS ).size == 0 )
		why = stock::text ( "the game's code exports nothing" );
	else if ( inlay_directory ( module, from, INLAY_IMPORTS ).size > 0 || inlay_directory ( module, from, INLAY_LATE_IMPORTS ).size > 0 )
		why = stock::text ( "the game's code uses other libraries" );
	else if ( inlay_directory ( module, from, INLAY_UNWINDING ).size > 0 )
		why = stock::text ( "the game's code has an unwind table" );
	else if ( inlay_directory ( module, from, INLAY_THREAD_VARIABLES ).size > 0 )
		why = stock::text ( "the game's code has thread_local variables" );
	else if ( inlay_directory ( module, from, INLAY_LOAD_SETTINGS ).size > 0 || stamping_read32 ( module, from.optional + 16 ) != 0 )
		why = stock::text ( "the game's code needs a start of its own" );
	else if ( into.table + ( into.sections + from.sections + 1 ) * STAMPING_SECTION_BYTES > into.headers_size )
		why = stock::text ( "the program has no room for more sections" );

	if ( !why.empty ( ) )
		return false;

	uint64_t next = inlay_section_at ( module, from, 0 ).address;

	for ( uint32_t i = 0; i < from.sections; i++ ) {

		inlay_section one = inlay_section_at ( module, from, i );
		bool held = static_cast < int64_t > ( one.raw ) + one.raw_size <= module.count ( );

		if ( !held || one.address != next || one.virtual_size == 0 ) {

			why = stock::text ( "the sections of the game's code do not follow each other" );

			return false;

		}

		next = ( next + one.virtual_size + from.section_align - 1 ) / from.section_align * from.section_align;

	}

	if ( static_cast < int64_t > ( inlay_end ( program, into ) + next ) > FILES_LOAD_MOST || program.count ( ) + module.count ( ) * 2ll > FILES_LOAD_MOST ) {

		why = stock::text ( "the program would be too large" );

		return false;

	}

	return true;

}

bool ship::inlay_relocate ( stock::list < uint8_t >& module, const pe_layout& from, uint32_t shift, uint64_t moved, stock::list < uint8_t >& blocks ) {

	inlay_range all = inlay_directory ( module, from, INLAY_RELOCATIONS );
	uint32_t start = 0;

	blocks.clear ( );

	if ( all.size == 0 )
		return true;

	if ( !stamping_offset ( module, from, all.address, start ) || static_cast < int64_t > ( start ) + all.size > module.count ( ) )
		return false;

	blocks.add ( module.data ( ) + start, static_cast < int32_t > ( all.size ) );

	for ( uint32_t at = 0; at < all.size; ) {

		uint32_t page = stamping_read32 ( blocks, at );
		uint32_t size = stamping_read32 ( blocks, at + 4 );

		if ( size < 8 || size % 4 != 0 || size > all.size - at )
			return false;

		for ( uint32_t i = 8; i < size; i += 2 ) {

			uint32_t entry = stamping_read16 ( blocks, at + i );
			uint32_t kind = entry >> 12;
			uint32_t place = 0;

			if ( kind == INLAY_RELOCATION_NONE )
				continue;

			if ( kind != INLAY_RELOCATION_WHOLE || !stamping_offset ( module, from, page + ( entry & 0xFFFu ), place ) || static_cast < int64_t > ( place ) + 8 > module.count ( ) )
				return false;

			inlay_put64 ( module, place, inlay_read64 ( module, place ) + moved );

		}

		stamping_put32 ( blocks, at, page + shift );
		at += size;

	}

	return true;

}

bool ship::inlay_exports ( stock::list < uint8_t >& module, const pe_layout& from, uint32_t shift ) {

	inlay_range all = inlay_directory ( module, from, INLAY_EXPORTS );
	uint32_t at = 0;

	if ( all.size < 40 || !stamping_offset ( module, from, all.address, at ) || static_cast < int64_t > ( at ) + 40 > module.count ( ) )
		return false;

	uint32_t calls = stamping_read32 ( module, at + 20 );
	uint32_t names = stamping_read32 ( module, at + 24 );

	if ( calls > INLAY_NAMES_MOST || names > INLAY_NAMES_MOST )
		return false;

	if ( !inlay_shift ( module, from, stamping_read32 ( module, at + 28 ), calls, shift ) || !inlay_shift ( module, from, stamping_read32 ( module, at + 32 ), names, shift ) )
		return false;

	stamping_put32 ( module, at + 12, stamping_read32 ( module, at + 12 ) + shift );

	for ( uint32_t field = 28; field < 40; field += 4 )
		stamping_put32 ( module, at + field, stamping_read32 ( module, at + field ) + shift );

	return true;

}

bool ship::inlay_shift ( stock::list < uint8_t >& module, const pe_layout& from, uint32_t address, uint32_t count, uint32_t shift ) {

	uint32_t at = 0;

	if ( count == 0 )
		return true;

	if ( !stamping_offset ( module, from, address, at ) || static_cast < int64_t > ( at ) + static_cast < int64_t > ( count ) * 4 > module.count ( ) )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		uint32_t value = stamping_read32 ( module, at + i * 4 );

		if ( value != 0 )
			stamping_put32 ( module, at + i * 4, value + shift );

	}

	return true;

}

void ship::inlay_append ( stock::list < uint8_t >& program, pe_layout& into, const uint8_t* name, inlay_section section, const uint8_t* bytes, uint32_t flags ) {

	uint32_t entry = into.table + into.sections * STAMPING_SECTION_BYTES;
	uint32_t raw = stamping_align ( static_cast < uint32_t > ( program.count ( ) ), into.file_align );
	uint32_t raw_size = stamping_align ( section.raw_size, into.file_align );

	if ( raw_size > 0 ) {

		program.resize ( static_cast < int32_t > ( raw + raw_size ) );
		stock::bytes_copy ( program.data ( ) + raw, bytes, section.raw_size );

	}

	stock::bytes_fill ( program.data ( ) + entry, 0, STAMPING_SECTION_BYTES );
	stock::bytes_copy ( program.data ( ) + entry, name, 8 );
	stamping_put32 ( program, entry + 8, section.virtual_size );
	stamping_put32 ( program, entry + 12, section.address );
	stamping_put32 ( program, entry + 16, raw_size );
	stamping_put32 ( program, entry + 20, raw_size > 0 ? raw : 0 );
	stamping_put32 ( program, entry + 36, flags );
	into.sections++;
	stamping_put16 ( program, into.header + 6, static_cast < uint16_t > ( into.sections ) );

}

ship::inlay_range ship::inlay_directory ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t which ) {

	inlay_range out;

	out.address = stamping_read32 ( program, layout.optional + 112 + which * 8 );
	out.size = stamping_read32 ( program, layout.optional + 116 + which * 8 );

	return out;

}

ship::inlay_section ship::inlay_section_at ( const stock::list < uint8_t >& program, const pe_layout& layout, uint32_t which ) {

	inlay_section out;
	uint32_t at = layout.table + which * STAMPING_SECTION_BYTES;

	out.virtual_size = stamping_read32 ( program, at + 8 );
	out.address = stamping_read32 ( program, at + 12 );
	out.raw_size = stamping_read32 ( program, at + 16 );
	out.raw = stamping_read32 ( program, at + 20 );

	return out;

}

uint32_t ship::inlay_end ( const stock::list < uint8_t >& program, const pe_layout& layout ) {

	uint32_t end = 0;

	for ( uint32_t i = 0; i < layout.sections; i++ ) {

		inlay_section one = inlay_section_at ( program, layout, i );

		end = stock::max ( end, one.address + stock::max ( one.virtual_size, one.raw_size ) );

	}

	return stamping_align ( end, layout.section_align );

}

uint64_t ship::inlay_read64 ( const stock::list < uint8_t >& bytes, uint32_t at ) {

	uint64_t value = 0;

	if ( static_cast < int64_t > ( at ) + 8 <= bytes.count ( ) )
		stock::bytes_copy ( &value, bytes.data ( ) + at, 8 );

	return value;

}

void ship::inlay_put64 ( stock::list < uint8_t >& bytes, uint32_t at, uint64_t value ) {

	if ( static_cast < int64_t > ( at ) + 8 <= bytes.count ( ) )
		stock::bytes_copy ( bytes.data ( ) + at, &value, 8 );

}