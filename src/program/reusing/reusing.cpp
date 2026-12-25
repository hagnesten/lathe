#include "program/reusing/reusing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/arguments/arguments.h"
#include "os/process/console/console.h"
#include "os/process/environment/environment.h"
#include "os/process/library/library.h"
#include "os/process/spawn/spawn.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hex/hex.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

bool program::reusing_asked ( ) {

	stock::text self;

	return os::program_path ( self ) == os::file_error::NONE && stock::equal_folded ( stock::path_name ( self ).get ( ), REUSING_PROGRAM );

}

program::reusing_unseen::reusing_unseen ( ) {

	reusing_track ( REUSING_TRACKER_STOPS );

}

program::reusing_unseen::~reusing_unseen ( ) {

	reusing_track ( REUSING_TRACKER_GOES_ON );

}

void program::reusing_track ( const char* asked ) {

	void* tracker = os::library_open ( REUSING_TRACKER );

	if ( !tracker )
		return;

	if ( void* found = os::library_find ( tracker, asked ) )
		reinterpret_cast < int32_t ( * ) ( ) > ( found ) ( );

	os::library_close ( tracker );

}

int32_t program::reusing_fail ( const char* why ) {

	stock::writer said;

	said.add ( "lathe: " ).add ( why ).letter ( '\n' );
	os::console_error ( said.get ( ), said.size ( ) );

	return 1;

}

bool program::reusing_load ( const stock::text& path, stock::list < uint8_t >& out ) {

	reusing_unseen unseen;

	return os::file_load ( path, out ) == os::file_error::NONE;

}

int32_t program::reusing_run ( const stock::list < stock::text >& arguments ) {

	stock::text folder;

	if ( os::folder_program ( folder ) != os::file_error::NONE )
		return reusing_fail ( "the folder of kept objects cannot be found" );

	if ( arguments.count ( ) == 3 && arguments [ 1 ] == REUSING_READY )
		return reusing_ready ( folder, arguments [ 2 ] );

	reusing_job job;

	if ( !reusing_load ( stock::path_join ( folder, REUSING_COMPILER ), job.lines ) )
		return reusing_fail ( "the compiler to run is not known" );

	job.compiler.set ( reinterpret_cast < const char* > ( job.lines.data ( ) ), job.lines.count ( ) );

	for ( int32_t i = 1; i < arguments.count ( ); i++ )
		job.given.push ( arguments [ i ] );

	if ( !reusing_read ( job ) || !reusing_begin ( folder, job ) )
		return reusing_compile ( job );

	stock::text objects = stock::path_join ( folder, REUSING_OBJECTS );
	stock::text listed = stock::path_join ( stock::path_join ( folder, REUSING_NAMES ), job.begun );
	stock::text key;

	if ( reusing_names_load ( listed, job ) && reusing_key ( job, key ) && reusing_take ( stock::path_join ( objects, key ), job.output ) ) {

		if ( job.output.ends ( ".pch" ) )
			reusing_header ( job.output, key );

		return 0;

	}

	stock::text read = stock::writer ( ).add ( job.output ).add ( ".d" ).take ( );
	int64_t since = os::calendar_now ( );

	const char* const asked [ ] = { "-Werror=date-time", "-sys-header-deps", "-MT", "read", "-dependency-file", read.get ( ) };

	for ( const char* one : asked ) {

		job.given.push ( stock::text ( "-Xclang" ) );
		job.given.push ( stock::text ( one ) );

	}

	int32_t code = reusing_compile ( job );
	bool known = reusing_names_load ( read, job );
	reusing_unseen unseen;

	if ( code != 0 || !job.silent || !known || !reusing_key ( job, key ) )
		return code;

	if ( reusing_settled ( job, stock::path_parent ( stock::path_parent ( folder ) ), since ) && reusing_keep ( stock::path_join ( objects, key ), job.output ) )
		reusing_names_save ( listed, job );

	if ( job.output.ends ( ".pch" ) )
		reusing_header ( job.output, key );

	return code;

}

int32_t program::reusing_ready ( const stock::text& folder, const stock::text& compiler ) {

	stock::text listing;

	if ( !reusing_listing ( stock::path_parent ( stock::path_parent ( folder ) ), listing ) )
		return reusing_fail ( "the sources cannot be listed" );

	if ( !os::folder_ready ( stock::path_join ( folder, REUSING_NAMES ) ) || !os::folder_ready ( stock::path_join ( folder, REUSING_OBJECTS ) ) )
		return reusing_fail ( "the folders of kept objects cannot be made" );

	if ( os::file_save ( stock::path_join ( folder, REUSING_COMPILER ), compiler.get ( ), compiler.size ( ) ) != os::file_error::NONE )
		return reusing_fail ( "the compiler's place cannot be written down" );

	if ( os::file_save ( stock::path_join ( folder, REUSING_LISTING ), listing.get ( ), listing.size ( ) ) != os::file_error::NONE )
		return reusing_fail ( "the list of sources cannot be written down" );

	reusing_trim ( stock::path_join ( folder, REUSING_OBJECTS ), REUSING_ROOM );
	reusing_trim ( stock::path_join ( folder, REUSING_NAMES ), REUSING_NAMES_ROOM );

	return 0;

}

bool program::reusing_listing ( const stock::text& root, stock::text& out ) {

	const char* const parts [ ] = { "src", "sdk" };
	stock::sha256 sum;

	for ( const char* part : parts ) {

		stock::list < os::folder_entry > entries;

		if ( os::folder_walk ( stock::path_join ( root, part ), entries ) != os::file_error::NONE )
			return false;

		os::folder_sort ( entries );
		reusing_put ( sum, stock::text ( part ) );

		for ( const os::folder_entry& entry : entries )
			if ( !entry.folder )
				reusing_put ( sum, entry.name );

	}

	out = reusing_finish ( sum );

	return true;

}

void program::reusing_trim ( const stock::text& folder, int64_t room ) {

	stock::list < os::folder_entry > entries;
	int64_t held = 0;

	if ( os::folder_list ( folder, entries ) != os::file_error::NONE )
		return;

	for ( const os::folder_entry& entry : entries )
		held += entry.size;

	while ( held > room && !entries.empty ( ) ) {

		int32_t oldest = 0;

		for ( int32_t i = 1; i < entries.count ( ); i++ )
			if ( entries [ i ].modified < entries [ oldest ].modified )
				oldest = i;

		os::file_remove ( stock::path_join ( folder, entries [ oldest ].name ) );
		held -= entries [ oldest ].size;
		entries.remove_fast ( oldest );

	}

}

bool program::reusing_response ( const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < uint8_t > bytes;
	stock::list < wchar_t > line;
	stock::list < stock::text > found;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	line.push ( L'x' );
	line.push ( L' ' );

	if ( bytes.count ( ) >= 2 && bytes [ 0 ] == 0xFF && bytes [ 1 ] == 0xFE ) {

		for ( int32_t i = 2; i + 1 < bytes.count ( ); i += 2 )
			line.push ( static_cast < wchar_t > ( bytes [ i ] | bytes [ i + 1 ] << 8 ) );

	} else {

		stock::list < wchar_t > wide;

		stock::widen ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), wide );
		line.add ( wide.data ( ), wide.count ( ) );

	}

	for ( wchar_t& letter : line )
		if ( letter == L'\r' || letter == L'\n' )
			letter = L' ';

	line.push ( 0 );
	os::arguments_split ( line.data ( ), found );

	for ( int32_t i = 1; i < found.count ( ); i++ )
		out.push ( found [ i ] );

	return true;

}

bool program::reusing_read ( reusing_job& job ) {

	stock::text source;
	int32_t sources = 0;
	bool compiles = false;

	for ( const stock::text& one : job.given ) {

		if ( !one.starts ( "@" ) )
			job.options.push ( one );
		else if ( !reusing_response ( one.part ( 1, one.size ( ) - 1 ), job.options ) )
			return false;

	}

	for ( const stock::text& option : job.options ) {

		compiles = compiles || option == "/c";

		if ( option.starts ( "/Fo" ) )
			job.output = option.part ( 3, option.size ( ) - 3 );
		else if ( option.starts ( "/clang:" ) && option.ends ( ".pch" ) )
			job.header = option.part ( 7, option.size ( ) - 7 );
		else if ( option.ends ( ".cpp" ) || option.ends ( ".CPP" ) || option.ends ( ".h" ) || option.ends ( ".H" ) ) {

			source = option;
			sources++;

		}

	}

	if ( job.output.ends ( "\\" ) || job.output.ends ( "/" ) )
		job.output = stock::writer ( ).add ( job.output ).add ( stock::path_stem ( stock::path_normalize ( source ) ) ).add ( ".obj" ).take ( );

	return compiles && sources == 1 && !job.output.empty ( );

}

bool program::reusing_begin ( const stock::text& folder, reusing_job& job ) {

	const char* const variables [ ] = { "CL", "_CL_", "CCC_OVERRIDE_OPTIONS", "CPATH", "CPLUS_INCLUDE_PATH", "INCLUDE", "EXTERNAL_INCLUDE", "SOURCE_DATE_EPOCH" };
	stock::sha256 sum;
	stock::writer facts;
	stock::text place;
	os::file_facts compiler;

	if ( os::file_look ( job.compiler, compiler ) != os::file_error::NONE || os::folder_current ( place ) != os::file_error::NONE )
		return false;

	reusing_put ( sum, place );

	facts.number ( compiler.size ).letter ( ' ' ).number ( compiler.modified );
	reusing_put ( sum, stock::text ( REUSING_FORMAT ) );
	reusing_put ( sum, job.compiler );
	reusing_put ( sum, facts.take ( ) );

	for ( const char* name : variables ) {

		stock::text value;

		os::environment_get ( name, value );
		reusing_put ( sum, value );

	}

	for ( const stock::text& option : job.options )
		reusing_put ( sum, option );

	stock::text header;

	if ( !reusing_load ( stock::path_join ( folder, REUSING_LISTING ), job.lines ) || ( !job.header.empty ( ) && !reusing_header ( job.header, header ) ) )
		return false;

	reusing_put ( sum, header );
	reusing_put ( sum, stock::text ( reinterpret_cast < const char* > ( job.lines.data ( ) ), job.lines.count ( ) ) );
	job.begun = reusing_finish ( sum );

	return true;

}

void program::reusing_put ( stock::sha256& into, const stock::text& words ) {

	int32_t size = words.size ( );

	into.add ( &size, sizeof ( size ) );
	into.add ( words.get ( ), size );

}

bool program::reusing_put_file ( stock::sha256& into, const stock::text& path ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	int32_t size = bytes.count ( );

	reusing_put ( into, path );
	into.add ( &size, sizeof ( size ) );
	into.add ( bytes.data ( ), size );

	return true;

}

bool program::reusing_header ( const stock::text& path, stock::text& out ) {

	reusing_unseen unseen;
	stock::text beside = stock::writer ( ).add ( path ).add ( ".sum" ).take ( );
	stock::list < uint8_t > bytes;
	stock::writer facts;
	uint8_t sum [ SHA256_SIZE ];
	int64_t size = 0;
	int64_t changed = 0;

	{

		os::file open;

		if ( open.open ( path, os::file_mode::READ ) != os::file_error::NONE || open.size ( size ) != os::file_error::NONE || open.changed ( changed ) != os::file_error::NONE )
			return false;

	}

	stock::text head = facts.number ( size ).letter ( ' ' ).number ( changed ).letter ( ' ' ).take ( );

	if ( os::file_load ( beside, bytes ) == os::file_error::NONE && bytes.count ( ) == head.size ( ) + SHA256_SIZE * 2 ) {

		stock::text noted ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		out = noted.part ( head.size ( ), SHA256_SIZE * 2 );

		if ( noted.starts ( head.get ( ) ) )
			return true;

	}

	if ( os::file_load ( path, bytes ) != os::file_error::NONE )
		return false;

	stock::sha256_of ( bytes.data ( ), bytes.count ( ), sum );
	out = stock::hex_write ( sum, SHA256_SIZE );

	stock::text noting = stock::writer ( ).add ( head ).add ( out ).take ( );

	os::file_replace ( beside, noting.get ( ), noting.size ( ), false );

	return true;

}

stock::text program::reusing_finish ( stock::sha256& from ) {

	uint8_t sum [ SHA256_SIZE ];

	from.finish ( sum );

	return stock::hex_write ( sum, SHA256_SIZE );

}

void program::reusing_names ( const char* letters, int32_t amount, stock::list < stock::text >& out ) {

	int32_t at = 0;

	out.clear ( );

	while ( at + 1 < amount && !( letters [ at ] == ':' && ( letters [ at + 1 ] == ' ' || letters [ at + 1 ] == '\r' || letters [ at + 1 ] == '\n' ) ) )
		at++;

	at++;

	while ( at < amount ) {

		stock::writer name;

		while ( at < amount && letters [ at ] != ' ' && letters [ at ] != '\r' && letters [ at ] != '\n' ) {

			char next = at + 1 < amount ? letters [ at + 1 ] : '\n';

			if ( letters [ at ] == '\\' && ( next == '\r' || next == '\n' ) )
				break;

			if ( ( letters [ at ] == '\\' && ( next == ' ' || next == '#' ) ) || ( letters [ at ] == '$' && next == '$' ) )
				at++;

			name.letter ( letters [ at++ ] );

		}

		if ( name.empty ( ) )
			at++;
		else
			out.push ( name.take ( ) );

	}

}

bool program::reusing_names_load ( const stock::text& path, reusing_job& job ) {

	if ( !reusing_load ( path, job.lines ) )
		return false;

	reusing_names ( reinterpret_cast < const char* > ( job.lines.data ( ) ), job.lines.count ( ), job.names );

	return !job.names.empty ( );

}

void program::reusing_names_save ( const stock::text& path, const reusing_job& job ) {

	reusing_unseen unseen;
	stock::writer out;

	out.letter ( ':' );

	for ( const stock::text& name : job.names ) {

		out.letter ( ' ' );

		for ( int32_t i = 0; i < name.size ( ); i++ ) {

			if ( name [ i ] == ' ' || name [ i ] == '#' )
				out.letter ( '\\' );
			else if ( name [ i ] == '$' )
				out.letter ( '$' );

			out.letter ( name [ i ] );

		}

	}

	os::file_replace ( path, out.get ( ), out.size ( ), false );

}

bool program::reusing_settled ( const reusing_job& job, const stock::text& root, int64_t since ) {

	for ( const stock::text& name : job.names ) {

		os::file open;
		int64_t changed = 0;

		if ( !stock::path_holds ( root, name ) || open.open ( name, os::file_mode::READ ) != os::file_error::NONE )
			return false;

		if ( open.changed ( changed ) != os::file_error::NONE || changed >= since - REUSING_MARGIN )
			return false;

	}

	return true;

}

bool program::reusing_key ( const reusing_job& job, stock::text& out ) {

	stock::sha256 sum;

	reusing_put ( sum, job.begun );

	for ( const stock::text& name : job.names )
		if ( !reusing_put_file ( sum, name ) )
			return false;

	out = reusing_finish ( sum );

	return true;

}

bool program::reusing_keep ( const stock::text& kept, const stock::text& output ) {

	reusing_unseen unseen;
	stock::list < uint8_t > bytes;
	uint8_t sum [ SHA256_SIZE ];

	if ( os::file_load ( output, bytes ) != os::file_error::NONE )
		return false;

	stock::sha256_of ( bytes.data ( ), bytes.count ( ), sum );
	bytes.add ( sum, SHA256_SIZE );

	return os::file_replace ( kept, bytes.data ( ), bytes.count ( ), false ) == os::file_error::NONE;

}

bool program::reusing_take ( const stock::text& kept, const stock::text& output ) {

	stock::list < uint8_t > bytes;
	uint8_t sum [ SHA256_SIZE ];

	if ( !reusing_load ( kept, bytes ) || bytes.count ( ) < SHA256_SIZE )
		return false;

	int32_t size = bytes.count ( ) - SHA256_SIZE;

	stock::sha256_of ( bytes.data ( ), size, sum );

	for ( int32_t i = 0; i < SHA256_SIZE; i++ )
		if ( bytes [ size + i ] != sum [ i ] )
			return false;

	return os::file_save ( output, bytes.data ( ), size ) == os::file_error::NONE;

}

int32_t program::reusing_compile ( reusing_job& job ) {

	os::spawn_settings settings;
	os::process compiler;

	settings.program = job.compiler;
	settings.arguments = job.given;

	if ( !compiler.start ( settings ) || !compiler.wait ( ) )
		return reusing_fail ( "the compiler does not start" );

	os::console_write ( compiler.output ( ).data ( ), compiler.output ( ).count ( ) );
	os::console_error ( compiler.error ( ).data ( ), compiler.error ( ).count ( ) );
	job.silent = compiler.output ( ).empty ( ) && compiler.error ( ).empty ( );

	return compiler.exit_code ( );

}