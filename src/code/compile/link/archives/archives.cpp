#include "code/compile/link/archives/archives.h"
#include "code/compile/link/objects/objects.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

bool code::archive_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 8 && stock::bytes_equal ( bytes, ARCHIVES_MAGIC, 8 );

}

int64_t code::archive_decimal ( const uint8_t* bytes, int32_t width, bool& fine ) {

	int64_t value = 0;
	int32_t digits = 0;

	for ( int32_t i = 0; i < width; i++ ) {

		if ( bytes [ i ] == ' ' )
			break;

		if ( bytes [ i ] < '0' || bytes [ i ] > '9' || digits >= 12 ) {

			fine = false;

			return 0;

		}

		value = value * 10 + ( bytes [ i ] - '0' );
		digits++;

	}

	fine = fine && digits > 0;

	return value;

}

int32_t code::archive_member_at ( const archive_file& from, int64_t header ) {

	int32_t low = 0;
	int32_t high = from.members.count ( ) - 1;

	while ( low <= high ) {

		int32_t middle = ( low + high ) / 2;

		if ( from.members [ middle ].header == header )
			return middle;

		if ( from.members [ middle ].header < header )
			low = middle + 1;
		else
			high = middle - 1;

	}

	return -1;

}

bool code::archive_read ( stock::list < uint8_t >& bytes, const char* path, archive_file& out, stock::writer& why ) {

	out = archive_file ( );
	out.path = stock::text ( path ? path : "" );
	out.bytes = stock::move ( bytes );

	const uint8_t* data = out.bytes.data ( );
	int64_t size = out.bytes.count ( );
	int64_t at = 8;
	int64_t long_names = -1;
	int64_t long_size = 0;
	int64_t first_linker = -1;
	int64_t first_size = 0;
	stock::list < int64_t > long_offsets;

	if ( !archive_is ( data, size ) ) {

		why.add ( "this is not an archive" );

		return false;

	}

	while ( at + ARCHIVES_HEADER_SIZE <= size ) {

		const uint8_t* header = data + at;
		bool fine = true;
		int64_t member_size = archive_decimal ( header + 48, 10, fine );

		if ( header [ 58 ] != '`' || header [ 59 ] != '\n' || !fine || member_size > size - at - ARCHIVES_HEADER_SIZE ) {

			why.add ( "the archive member at byte " ).number ( at ).add ( " is damaged" );

			return false;

		}

		int32_t name_size = 16;

		while ( name_size > 0 && header [ name_size - 1 ] == ' ' )
			name_size--;

		stock::text name ( reinterpret_cast < const char* > ( header ), name_size );

		if ( name == "/" ) {

			if ( first_linker < 0 ) {

				first_linker = at + ARCHIVES_HEADER_SIZE;
				first_size = member_size;

			}

		} else if ( name == "//" ) {

			long_names = at + ARCHIVES_HEADER_SIZE;
			long_size = member_size;

		} else if ( !name.starts ( "/<" ) && name != "/SYM64/" && name != "__.SYMDEF" ) {

			archive_member& member = out.members.emplace ( );
			int64_t offset = -1;

			if ( name.size ( ) > 1 && name [ 0 ] == '/' ) {

				bool digits = true;

				offset = archive_decimal ( header + 1, 15, digits );

				if ( !digits )
					offset = -1;

			}

			if ( offset < 0 && name.size ( ) > 1 && name [ name.size ( ) - 1 ] == '/' )
				name = name.part ( 0, name.size ( ) - 1 );

			member.name = name;
			member.header = at;
			member.offset = at + ARCHIVES_HEADER_SIZE;
			member.size = member_size;
			long_offsets.push ( offset );

		}

		at += ARCHIVES_HEADER_SIZE + member_size;
		at += at & 1;

	}

	for ( int32_t m = 0; m < out.members.count ( ); m++ ) {

		int64_t offset = long_offsets [ m ];

		if ( offset < 0 )
			continue;

		if ( long_names < 0 || offset >= long_size ) {

			why.add ( "a member's long name points outside the name table" );

			return false;

		}

		int64_t end = offset;

		while ( end < long_size && data [ long_names + end ] != 0 && data [ long_names + end ] != '\n' )
			end++;

		if ( end > offset && data [ long_names + end - 1 ] == '/' )
			end--;

		out.members [ m ].name = stock::text ( reinterpret_cast < const char* > ( data + long_names + offset ), static_cast < int32_t > ( end - offset ) );

	}

	if ( first_linker < 0 )
		return archive_index_members ( out, why );

	if ( first_size < 4 ) {

		why.add ( "the archive's symbol index is damaged" );

		return false;

	}

	const uint8_t* index = data + first_linker;
	int64_t count = static_cast < int64_t > ( index [ 0 ] ) << 24 | index [ 1 ] << 16 | index [ 2 ] << 8 | index [ 3 ];

	if ( count > ( first_size - 4 ) / 4 ) {

		why.add ( "the archive's symbol index is damaged" );

		return false;

	}

	int64_t names = 4 + count * 4;

	for ( int64_t i = 0; i < count; i++ ) {

		const uint8_t* entry = index + 4 + i * 4;
		int64_t header = static_cast < int64_t > ( entry [ 0 ] ) << 24 | entry [ 1 ] << 16 | entry [ 2 ] << 8 | entry [ 3 ];
		int64_t end = names;

		while ( end < first_size && index [ end ] != 0 )
			end++;

		if ( end >= first_size ) {

			why.add ( "the archive's symbol index is damaged" );

			return false;

		}

		stock::text symbol ( reinterpret_cast < const char* > ( index + names ), static_cast < int32_t > ( end - names ) );
		int32_t member = archive_member_at ( out, header );

		names = end + 1;

		if ( member >= 0 && !out.symbols.has ( symbol ) )
			out.symbols.set ( symbol, member );

	}

	return true;

}

bool code::archive_index_members ( archive_file& out, stock::writer& why ) {

	for ( int32_t m = 0; m < out.members.count ( ); m++ ) {

		const archive_member& member = out.members [ m ];
		const uint8_t* bytes = out.bytes.data ( ) + member.offset;

		if ( coff_is_import ( bytes, member.size ) ) {

			import_entry entry;
			stock::writer ignored;

			if ( !import_read ( bytes, member.size, entry, ignored ) )
				continue;

			stock::writer imported;

			imported.add ( "__imp_" ).add ( entry.symbol );
			out.symbols.set ( imported.take ( ), m );

			if ( entry.kind == ARCHIVES_IMPORT_CODE && !out.symbols.has ( entry.symbol ) )
				out.symbols.set ( entry.symbol, m );

			continue;

		}

		coff_object object;
		stock::writer ignored;

		if ( !objects_read ( bytes, member.size, member.name.get ( ), object, ignored ) )
			continue;

		for ( const coff_symbol& one : object.symbols )
			if ( coff_is_global ( one ) && ( one.section != COFF_UNDEFINED || one.value > 0 ) && !out.symbols.has ( one.name ) )
				out.symbols.set ( one.name, m );

	}

	if ( out.members.empty ( ) ) {

		why.add ( "the archive has no members" );

		return false;

	}

	return true;

}

stock::text code::import_strip ( const stock::text& symbol, bool undecorate ) {

	int32_t first = 0;
	int32_t end = symbol.size ( );

	if ( end > 0 && ( symbol [ 0 ] == '?' || symbol [ 0 ] == '@' || symbol [ 0 ] == '_' ) )
		first = 1;

	if ( undecorate ) {

		int32_t at = symbol.find ( "@", first );

		if ( at >= 0 )
			end = at;

	}

	return symbol.part ( first, end - first );

}

bool code::import_read ( const uint8_t* bytes, int64_t size, import_entry& out, stock::writer& why ) {

	out = import_entry ( );

	if ( !coff_is_import ( bytes, size ) ) {

		why.add ( "this is not an import entry" );

		return false;

	}

	int64_t data_size = coff_get32 ( bytes + 12 );
	uint16_t flags = coff_get16 ( bytes + 18 );
	int32_t name_kind = ( flags >> 2 ) & 7;
	stock::text parts [ 3 ];
	int32_t found = 0;
	int64_t at = 20;

	if ( data_size > size - 20 || data_size < 2 ) {

		why.add ( "the import entry is damaged" );

		return false;

	}

	while ( found < 3 && at < 20 + data_size ) {

		int64_t end = at;

		while ( end < 20 + data_size && bytes [ end ] != 0 )
			end++;

		if ( end >= 20 + data_size )
			break;

		parts [ found++ ] = stock::text ( reinterpret_cast < const char* > ( bytes + at ), static_cast < int32_t > ( end - at ) );
		at = end + 1;

	}

	if ( found < 2 || parts [ 0 ].empty ( ) || parts [ 1 ].empty ( ) || ( flags & 3 ) > ARCHIVES_IMPORT_CONST || name_kind > ARCHIVES_NAME_EXPORT_AS || ( name_kind == ARCHIVES_NAME_EXPORT_AS && found < 3 ) ) {

		why.add ( "the import entry is damaged" );

		return false;

	}

	out.machine = coff_get16 ( bytes + 6 );
	out.symbol = parts [ 0 ];
	out.dll = parts [ 1 ];
	out.hint = coff_get16 ( bytes + 16 );
	out.kind = static_cast < uint8_t > ( flags & 3 );
	out.by_ordinal = name_kind == ARCHIVES_NAME_ORDINAL;

	if ( name_kind == ARCHIVES_NAME_PLAIN )
		out.name = parts [ 0 ];
	else if ( name_kind == ARCHIVES_NAME_NO_PREFIX )
		out.name = import_strip ( parts [ 0 ], false );
	else if ( name_kind == ARCHIVES_NAME_UNDECORATE )
		out.name = import_strip ( parts [ 0 ], true );
	else if ( name_kind == ARCHIVES_NAME_EXPORT_AS )
		out.name = parts [ 2 ];

	return true;

}