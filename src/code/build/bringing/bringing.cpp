#include "code/build/bringing/bringing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/control/control.h"
#include "sdk/lathe/basics.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool code::bringing_fits ( const stock::text& sdk ) {

	stock::list < uint8_t > bytes;

	if ( !os::file_exists ( stock::path_join ( sdk, stock::text ( BRINGING_HEADER ) ) ) || os::file_load ( stock::path_join ( sdk, stock::text ( BRINGING_BASICS ) ), bytes ) != os::file_error::NONE )
		return false;

	stock::text words ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );
	stock::text line = stock::writer ( ).add ( BRINGING_VERSION ).natural ( LATHE_SDK_VERSION ).add ( "u" ).take ( );

	return words.find ( line.get ( ) ) >= 0;

}

bool code::bringing_pack ( const stock::text& folder, stock::list < uint8_t >& out ) {

	stock::list < os::folder_entry > entries;

	out.clear ( );

	if ( os::folder_walk ( folder, entries ) != os::file_error::NONE )
		return false;

	os::folder_sort ( entries );

	for ( const os::folder_entry& one : entries ) {

		if ( one.folder )
			continue;

		stock::list < uint8_t > bytes;
		bringing_head head;

		if ( os::file_load ( stock::path_join ( folder, one.name ), bytes ) != os::file_error::NONE )
			return false;

		head.name = static_cast < uint32_t > ( one.name.size ( ) );
		head.size = static_cast < uint32_t > ( bytes.count ( ) );
		out.add ( reinterpret_cast < const uint8_t* > ( &head ), sizeof ( head ) );
		out.add ( reinterpret_cast < const uint8_t* > ( one.name.get ( ) ), one.name.size ( ) );
		out.add ( bytes.data ( ), bytes.count ( ) );

	}

	return !out.empty ( );

}

bool code::bringing_look ( const stock::text& program, bringing_end& end, int64_t& from ) {

	os::file at;
	int64_t size = 0;
	int64_t got = 0;

	if ( at.open ( program, os::file_mode::READ, os::file_share::ALL ) != os::file_error::NONE || at.size ( size ) != os::file_error::NONE )
		return false;

	int64_t tail = size - static_cast < int64_t > ( sizeof ( end ) );

	if ( tail < 0 || at.read_at ( tail, &end, sizeof ( end ), got ) != os::file_error::NONE || got != sizeof ( end ) )
		return false;

	if ( end.mark != BRINGING_MARK || end.size > BRINGING_MOST || static_cast < int64_t > ( end.size ) > tail )
		return false;

	from = tail - static_cast < int64_t > ( end.size );

	return true;

}

bool code::bringing_drop ( const stock::text& program ) {

	bringing_end end;
	int64_t from = 0;

	if ( !bringing_look ( program, end, from ) )
		return true;

	os::file at;

	return at.open ( program, os::file_mode::UPDATE ) == os::file_error::NONE && at.truncate ( from ) == os::file_error::NONE;

}

bool code::bringing_add ( const stock::text& program, const stock::text& folder ) {

	stock::list < uint8_t > packed;
	bringing_end end;
	os::file at;
	int64_t size = 0;

	if ( !bringing_pack ( folder, packed ) || packed.count ( ) > BRINGING_MOST || !bringing_drop ( program ) )
		return false;

	end.mark = BRINGING_MARK;
	end.size = static_cast < uint64_t > ( packed.count ( ) );
	end.hash = stock::hash_bytes ( packed.data ( ), packed.count ( ) );
	packed.add ( reinterpret_cast < const uint8_t* > ( &end ), sizeof ( end ) );

	if ( at.open ( program, os::file_mode::UPDATE ) != os::file_error::NONE || at.size ( size ) != os::file_error::NONE )
		return false;

	return at.write_at ( size, packed.data ( ), packed.count ( ) ) == os::file_error::NONE;

}

bool code::bringing_unpack ( const stock::list < uint8_t >& packed, const stock::text& folder ) {

	int64_t at = 0;
	int64_t size = packed.count ( );

	while ( at < size ) {

		bringing_head head;

		if ( size - at < static_cast < int64_t > ( sizeof ( head ) ) )
			return false;

		stock::bytes_copy ( &head, packed.data ( ) + at, sizeof ( head ) );
		at += sizeof ( head );

		if ( head.name == 0 || head.name > BRINGING_NAME_MOST || size - at < static_cast < int64_t > ( head.name ) + static_cast < int64_t > ( head.size ) )
			return false;

		stock::text name ( reinterpret_cast < const char* > ( packed.data ( ) + at ), static_cast < int32_t > ( head.name ) );
		stock::text path = stock::path_normalize ( stock::path_join ( folder, name ) );

		at += head.name;

		if ( !stock::path_holds ( stock::path_normalize ( folder ), path ) || !os::folder_ready ( stock::path_parent ( path ) ) )
			return false;

		if ( os::file_save ( path, packed.data ( ) + at, head.size ) != os::file_error::NONE )
			return false;

		at += head.size;

	}

	return true;

}

bool code::bringing_open ( const stock::text& program, const stock::text& home, stock::text& sdk ) {

	bringing_end end;
	int64_t from = 0;

	if ( !bringing_look ( program, end, from ) )
		return false;

	stock::text name = stock::writer ( ).hex ( end.hash, 16 ).take ( );
	stock::text base = stock::path_join ( home, stock::text ( BRINGING_FOLDER ) );
	stock::text kept = stock::path_join ( base, name );
	stock::text inside = stock::path_join ( stock::path_join ( kept, stock::text ( BRINGING_FOLDER ) ), stock::text ( BRINGING_INSIDE ) );
	stock::text header = stock::path_join ( inside, stock::text ( BRINGING_HEADER ) );

	if ( os::file_exists ( header ) ) {

		sdk = inside;

		return true;

	}

	os::file at;
	stock::list < uint8_t > packed;
	int64_t got = 0;

	packed.resize ( static_cast < int32_t > ( end.size ) );

	if ( at.open ( program, os::file_mode::READ, os::file_share::ALL ) != os::file_error::NONE || at.read_at ( from, packed.data ( ), packed.count ( ), got ) != os::file_error::NONE || got != packed.count ( ) )
		return false;

	if ( stock::hash_bytes ( packed.data ( ), packed.count ( ) ) != end.hash || !os::folder_ready ( base ) )
		return false;

	stock::text making = stock::writer ( ).add ( kept ).add ( "-" ).number ( os::process_id ( ) ).take ( );
	bool fine = bringing_unpack ( packed, stock::path_join ( making, stock::text ( BRINGING_FOLDER ) ) );

	if ( fine )
		fine = os::file_rename ( making, kept ) == os::file_error::NONE;

	if ( !fine )
		os::folder_remove_tree ( making );

	if ( !os::file_exists ( header ) )
		return false;

	sdk = inside;

	return true;

}