#include "models/usd/package/package.h"
#include "stock/codecs/crc/crc.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool models::package_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 4 && bytes [ 0 ] == 'P' && bytes [ 1 ] == 'K' && bytes [ 2 ] == 3 && bytes [ 3 ] == 4;

}

uint32_t models::package_number ( const package& held, int64_t at, int32_t bytes ) {

	uint32_t made = 0;

	if ( at >= 0 && at <= held.bytes.count ( ) - bytes )
		stock::bytes_copy ( &made, held.bytes.data ( ) + at, bytes );

	return made;

}

bool models::package_open ( package& out, stock::text& why ) {

	int64_t size = out.bytes.count ( );
	int64_t end = size - PACKAGE_END;

	while ( end > 0 && end > size - PACKAGE_END - PACKAGE_END_REACH && package_number ( out, end, 4 ) != PACKAGE_END_MARK )
		end--;

	why = stock::text ( "the package is damaged" );

	if ( end < 0 || package_number ( out, end, 4 ) != PACKAGE_END_MARK )
		return false;

	int32_t count = static_cast < int32_t > ( package_number ( out, end + 10, 2 ) );
	int64_t at = package_number ( out, end + 16, 4 );

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t letters = package_number ( out, at + 28, 2 );
		int64_t local = package_number ( out, at + 42, 4 );
		package_entry one;

		if ( package_number ( out, at, 4 ) != PACKAGE_ENTRY_MARK || at + PACKAGE_ENTRY + letters > end || package_number ( out, local, 4 ) != PACKAGE_LOCAL_MARK )
			return false;

		stock::text name = stock::path_normalize ( stock::text ( reinterpret_cast < const char* > ( out.bytes.data ( ) ) + at + PACKAGE_ENTRY, static_cast < int32_t > ( letters ) ) );

		if ( package_number ( out, at + 10, 2 ) != 0 || ( package_number ( out, at + 8, 2 ) & 1 ) ) {

			why = stock::writer ( ).add ( "the package holds " ).add ( name ).add ( " packed, and a USD package holds its files as they are" ).take ( );

			return false;

		}

		one.from = local + PACKAGE_LOCAL + package_number ( out, local + 26, 2 ) + package_number ( out, local + 28, 2 );
		one.size = package_number ( out, at + 24, 4 );

		if ( one.from + one.size > size )
			return false;

		if ( out.first.empty ( ) )
			out.first = name;

		out.entries.set ( name, one );
		at += PACKAGE_ENTRY + letters + package_number ( out, at + 30, 2 ) + package_number ( out, at + 32, 2 );

	}

	if ( out.first.empty ( ) )
		return false;

	why = stock::text ( );

	return true;

}

bool models::package_file ( const package& held, const stock::text& name, stock::list < uint8_t >& out ) {

	const package_entry* found = held.entries.find ( name );

	out.clear ( );

	if ( !found )
		return false;

	out.add ( held.bytes.data ( ) + found->from, static_cast < int32_t > ( found->size ) );

	return true;

}

void models::package_put ( stock::list < uint8_t >& out, uint64_t value, int32_t bytes ) {

	out.add ( reinterpret_cast < const uint8_t* > ( &value ), bytes );

}

void models::package_write ( const stock::list < stock::text >& names, const stock::list < stock::list < uint8_t > >& files, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > table;

	out.clear ( );

	for ( int32_t i = 0; i < names.count ( ); i++ ) {

		uint32_t sum = stock::crc32 ( files [ i ].data ( ), files [ i ].count ( ) );
		int32_t start = out.count ( );
		int32_t letters = names [ i ].size ( );
		int32_t body = start + PACKAGE_LOCAL + letters + 4;
		int32_t padding = ( PACKAGE_ALIGN - body % PACKAGE_ALIGN ) % PACKAGE_ALIGN + 4;

		package_put ( out, PACKAGE_LOCAL_MARK, 4 );
		package_put ( table, PACKAGE_ENTRY_MARK, 4 );
		package_put ( table, 10, 2 );

		for ( stock::list < uint8_t >* one = &out; one; one = one == &out ? &table : nullptr ) {

			package_put ( *one, 10, 2 );
			package_put ( *one, 0, 4 );
			package_put ( *one, 0x00210000, 4 );
			package_put ( *one, sum, 4 );
			package_put ( *one, static_cast < uint64_t > ( files [ i ].count ( ) ), 4 );
			package_put ( *one, static_cast < uint64_t > ( files [ i ].count ( ) ), 4 );
			package_put ( *one, static_cast < uint64_t > ( letters ), 2 );

		}

		package_put ( out, static_cast < uint64_t > ( padding ), 2 );
		out.add ( reinterpret_cast < const uint8_t* > ( names [ i ].get ( ) ), letters );
		package_put ( out, 0x1986, 2 );
		package_put ( out, static_cast < uint64_t > ( padding - 4 ), 2 );
		out.resize ( out.count ( ) + padding - 4 );
		out.add ( files [ i ].data ( ), files [ i ].count ( ) );
		package_put ( table, 0, 8 );
		package_put ( table, 0, 4 );
		package_put ( table, static_cast < uint64_t > ( start ), 4 );
		table.add ( reinterpret_cast < const uint8_t* > ( names [ i ].get ( ) ), letters );

	}

	int32_t at = out.count ( );

	out.add ( table.data ( ), table.count ( ) );
	package_put ( out, PACKAGE_END_MARK, 4 );
	package_put ( out, 0, 4 );
	package_put ( out, static_cast < uint64_t > ( names.count ( ) ), 2 );
	package_put ( out, static_cast < uint64_t > ( names.count ( ) ), 2 );
	package_put ( out, static_cast < uint64_t > ( table.count ( ) ), 4 );
	package_put ( out, static_cast < uint64_t > ( at ), 4 );
	package_put ( out, 0, 2 );

}