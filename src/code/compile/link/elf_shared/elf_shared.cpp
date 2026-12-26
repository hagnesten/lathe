#include "code/compile/link/elf_shared/elf_shared.h"
#include "code/compile/link/reaches/reaches.h"
#include "stock/strings/paths/paths.h"

bool code::elf_shared_is ( const uint8_t* bytes, int64_t size ) {

	return size >= ELF_SHARED_HEADER && bytes [ 0 ] == 0x7F && bytes [ 1 ] == 'E' && bytes [ 2 ] == 'L' && bytes [ 3 ] == 'F' && bytes [ 4 ] == 2 && bytes [ 5 ] == 1 && coff_get16 ( bytes + 16 ) == ELF_SHARED_KIND && reaches_coff_machine ( coff_get16 ( bytes + 18 ) ) != COFF_MACHINE_UNKNOWN;

}

bool code::elf_shared_within ( const elf_shared_reading& r, int64_t at, int64_t size ) {

	return at >= 0 && size >= 0 && at <= r.size && size <= r.size - at;

}

int64_t code::elf_shared_place ( const elf_shared_reading& r, uint64_t address ) {

	int64_t table = static_cast < int64_t > ( coff_get64 ( r.bytes + 32 ) );
	int32_t count = coff_get16 ( r.bytes + 56 );

	for ( int32_t i = 0; i < count && elf_shared_within ( r, table, ( i + 1 ) * ELF_SHARED_SEGMENT ); i++ ) {

		const uint8_t* one = r.bytes + table + i * ELF_SHARED_SEGMENT;
		uint64_t from = coff_get64 ( one + 16 );

		if ( coff_get32 ( one ) == ELF_SHARED_LOAD && address >= from && address - from < coff_get64 ( one + 32 ) )
			return static_cast < int64_t > ( coff_get64 ( one + 8 ) + address - from );

	}

	return -1;

}

bool code::elf_shared_tables ( elf_shared_reading& r ) {

	int64_t table = static_cast < int64_t > ( coff_get64 ( r.bytes + 32 ) );
	int32_t count = coff_get16 ( r.bytes + 56 );
	int64_t at = -1;
	int64_t end = 0;

	for ( int32_t i = 0; i < count && elf_shared_within ( r, table, ( i + 1 ) * ELF_SHARED_SEGMENT ); i++ ) {

		const uint8_t* one = r.bytes + table + i * ELF_SHARED_SEGMENT;

		if ( coff_get32 ( one ) != ELF_SHARED_DYNAMIC )
			continue;

		at = static_cast < int64_t > ( coff_get64 ( one + 8 ) );
		end = static_cast < int64_t > ( coff_get64 ( one + 32 ) );

	}

	if ( at < 0 || !elf_shared_within ( r, at, end ) )
		return false;

	for ( int64_t i = 0; i + 16 <= end; i += 16 ) {

		int64_t tag = static_cast < int64_t > ( coff_get64 ( r.bytes + at + i ) );
		uint64_t value = coff_get64 ( r.bytes + at + i + 8 );

		if ( tag == 0 )
			break;

		if ( tag == ELF_SHARED_TAG_NAMES )
			r.names = elf_shared_place ( r, value );
		else if ( tag == ELF_SHARED_TAG_SYMBOLS )
			r.symbols = elf_shared_place ( r, value );
		else if ( tag == ELF_SHARED_TAG_NAMES_SIZE )
			r.names_size = static_cast < int64_t > ( value );
		else if ( tag == ELF_SHARED_TAG_CALLED )
			r.called = static_cast < int64_t > ( value );

	}

	return r.names > 0 && r.symbols > 0 && elf_shared_within ( r, r.names, r.names_size );

}

bool code::elf_shared_word ( const elf_shared_reading& r, int64_t at, stock::text& out ) {

	if ( at < 0 || at >= r.names_size )
		return false;

	const char* letters = reinterpret_cast < const char* > ( r.bytes + r.names );
	int64_t end = at;

	while ( end < r.names_size && letters [ end ] )
		end++;

	if ( end == r.names_size )
		return false;

	out = stock::text ( letters + at, static_cast < int32_t > ( end - at ) );

	return true;

}

bool code::elf_shared_read ( const uint8_t* bytes, int64_t size, const stock::text& path, link_shared& out, stock::writer& why ) {

	elf_shared_reading r;

	r.bytes = bytes;
	r.size = size;
	out = link_shared ( );

	if ( !elf_shared_is ( bytes, size ) || !elf_shared_tables ( r ) ) {

		why.add ( "the shared library is damaged" );

		return false;

	}

	if ( !elf_shared_word ( r, r.called, out.name ) || out.name.empty ( ) )
		out.name = stock::path_name ( path );

	int64_t sections = static_cast < int64_t > ( coff_get64 ( bytes + 40 ) );
	int32_t count = coff_get16 ( bytes + 60 );
	int64_t symbols = 0;

	for ( int32_t i = 0; i < count && elf_shared_within ( r, sections, static_cast < int64_t > ( i + 1 ) * ELF_SHARED_SECTION ); i++ ) {

		const uint8_t* one = bytes + sections + static_cast < int64_t > ( i ) * ELF_SHARED_SECTION;

		if ( coff_get32 ( one + 4 ) == ELF_SHARED_SYMBOLS_SECTION )
			symbols = static_cast < int64_t > ( coff_get64 ( one + 32 ) ) / ELF_SHARED_SYMBOL;

	}

	if ( symbols == 0 && r.names > r.symbols )
		symbols = ( r.names - r.symbols ) / ELF_SHARED_SYMBOL;

	if ( symbols > size / ELF_SHARED_SYMBOL || !elf_shared_within ( r, r.symbols, symbols * ELF_SHARED_SYMBOL ) ) {

		why.add ( "the symbols of the shared library are cut short" );

		return false;

	}

	for ( int64_t i = 1; i < symbols; i++ ) {

		const uint8_t* one = bytes + r.symbols + i * ELF_SHARED_SYMBOL;
		int32_t kind = one [ 4 ] & 15;
		stock::text name;

		if ( ( one [ 4 ] >> 4 ) == ELF_SHARED_LOCAL || !elf_shared_word ( r, coff_get32 ( one ), name ) || name.empty ( ) )
			continue;

		if ( coff_get16 ( one + 6 ) == 0 ) {

			out.asked.set ( name, true );

			continue;

		}

		out.names.set ( name, kind == ELF_SHARED_FUNCTION || kind == ELF_SHARED_CHOSEN_AT_START ? link_shared_kind::CODE : kind == ELF_SHARED_THREAD ? link_shared_kind::THREAD : link_shared_kind::DATA );

	}

	return true;

}