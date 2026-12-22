#include "os/files/folders/folders.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/linux/files/files.h"
#include "os/time/clock/clock.h"
#include "os/process/control/control.h"
#include "os/process/environment/environment.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

os::file_error os::folder_walk ( const stock::text& path, stock::list < folder_entry >& out ) {

	stock::list < folder_entry > pending;
	stock::list < folder_entry > found;

	out.clear ( );

	file_error first = folder_list ( path, found );

	if ( first != file_error::NONE )
		return first;

	for ( int32_t i = found.count ( ) - 1; i >= 0; i-- )
		pending.push ( stock::move ( found [ i ] ) );

	while ( !pending.empty ( ) ) {

		folder_entry next = stock::move ( pending.back ( ) );
		stock::text name = next.name;
		bool inside = next.folder && !next.link;

		pending.pop ( );
		out.push ( stock::move ( next ) );

		if ( !inside )
			continue;

		file_error bad = folder_list ( stock::path_join ( path, name ), found );

		if ( bad != file_error::NONE && first == file_error::NONE )
			first = bad;

		for ( int32_t i = found.count ( ) - 1; i >= 0; i-- ) {

			found [ i ].name = stock::path_join ( name, found [ i ].name );
			pending.push ( stock::move ( found [ i ] ) );

		}

	}

	return first;

}

void os::folder_sort ( stock::list < folder_entry >& entries ) {

	int32_t count = entries.count ( );

	for ( int32_t i = count / 2 - 1; i >= 0; i-- )
		folder_sink ( entries, i, count );

	for ( int32_t last = count - 1; last > 0; last-- ) {

		stock::swap ( entries [ 0 ], entries [ last ] );
		folder_sink ( entries, 0, last );

	}

}

bool os::folder_ready ( const stock::text& folder ) {

	stock::list < stock::text > missing;
	stock::text walk = folder;

	while ( !walk.empty ( ) && !file_is_folder ( walk ) ) {

		missing.push ( walk );

		stock::text parent = stock::path_parent ( walk );

		if ( parent == walk )
			break;

		walk = parent;

	}

	for ( int32_t i = missing.count ( ) - 1; i >= 0; i-- ) {

		file_error made = folder_create ( missing [ i ] );

		if ( made != file_error::NONE && !file_is_folder ( missing [ i ] ) )
			return false;

	}

	return file_is_folder ( folder );

}

void os::folder_sink ( stock::list < folder_entry >& entries, int32_t from, int32_t count ) {

	for ( ;; ) {

		int32_t child = from * 2 + 1;

		if ( child >= count )
			return;

		if ( child + 1 < count && entries [ child ].name < entries [ child + 1 ].name )
			child++;

		if ( !( entries [ from ].name < entries [ child ].name ) )
			return;

		stock::swap ( entries [ from ], entries [ child ] );
		from = child;

	}

}

os::file_error os::folder_program ( stock::text& out ) {

	stock::text path;
	file_error bad = program_path ( path );

	out = stock::path_parent ( path );

	return bad;

}

#if defined ( _WIN32 )

os::file_error os::folder_create ( const stock::text& path ) {

	stock::list < wchar_t > wide;
	stock::list < int32_t > missing;
	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	auto make = [ & ] ( int32_t length ) {

		stock::list < wchar_t > part;

		part.add ( wide.data ( ), length );
		part.push ( 0 );

		if ( CreateDirectoryW ( part.data ( ), nullptr ) )
			return 0u;

		uint32_t code = GetLastError ( );

		if ( code != WIN32_ERROR_ALREADY_EXISTS )
			return code;

		uint32_t attributes = GetFileAttributesW ( part.data ( ) );

		return attributes != WIN32_ATTRIBUTES_INVALID && ( attributes & WIN32_ATTRIBUTE_DIRECTORY ) == 0 ? WIN32_ERROR_DIRECTORY : 0u;

	};

	int32_t root = win32_path_root ( wide.data ( ), wide.count ( ) );
	int32_t length = wide.count ( );
	uint32_t code = make ( length );

	while ( code == WIN32_ERROR_PATH_NOT_FOUND ) {

		missing.push ( length );

		while ( length > root && wide [ length - 1 ] != L'\\' )
			length--;

		length--;

		if ( length < root )
			return file_error::NOT_FOUND;

		code = make ( length );

	}

	for ( int32_t i = missing.count ( ) - 1; i >= 0 && code == 0; i-- )
		code = make ( missing [ i ] );

	return win32_error ( code );

}

os::file_error os::folder_remove ( const stock::text& path ) {

	stock::list < wchar_t > wide;
	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	if ( !RemoveDirectoryW ( wide.data ( ) ) )
		return win32_error ( GetLastError ( ) );

	return file_error::NONE;

}

os::file_error os::folder_remove_tree ( const stock::text& path ) {

	stock::list < wchar_t > wide;
	stock::list < folder_entry > entries;
	file_facts facts;
	file_error bad = win32_path ( path, wide );

	if ( bad == file_error::NONE )
		bad = file_look ( path, facts );

	if ( bad != file_error::NONE )
		return bad;

	if ( !facts.folder )
		return file_error::NOT_FOLDER;

	if ( wide.count ( ) <= win32_path_root ( wide.data ( ), wide.count ( ) ) )
		return file_error::DENIED;

	if ( facts.link )
		return folder_remove ( path );

	file_error first = folder_walk ( path, entries );

	for ( int32_t i = entries.count ( ) - 1; i >= 0; i-- ) {

		stock::text full = stock::path_join ( path, entries [ i ].name );

		bad = entries [ i ].folder ? folder_remove ( full ) : file_remove ( full );

		if ( bad != file_error::NONE && first == file_error::NONE )
			first = bad;

	}

	bad = folder_remove ( path );

	return first != file_error::NONE ? first : bad;

}

os::file_error os::folder_list ( const stock::text& path, stock::list < folder_entry >& out ) {

	stock::list < wchar_t > wide;
	win32_find_data found;

	out.clear ( );

	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	uint32_t attributes = GetFileAttributesW ( wide.data ( ) );

	if ( attributes != WIN32_ATTRIBUTES_INVALID && ( attributes & WIN32_ATTRIBUTE_DIRECTORY ) == 0 )
		return file_error::NOT_FOLDER;

	if ( wide.back ( ) != L'\\' )
		wide.push ( L'\\' );

	wide.push ( L'*' );
	wide.push ( 0 );

	void* search = FindFirstFileExW ( wide.data ( ), WIN32_FIND_BASIC, &found, 0, nullptr, WIN32_FIND_LARGE_FETCH );

	if ( search == WIN32_HANDLE_NONE ) {

		uint32_t code = GetLastError ( );

		return code == WIN32_ERROR_FILE_NOT_FOUND ? file_error::NONE : win32_error ( code );

	}

	do {

		int32_t length = stock::wide_length ( found.name );
		bool dots = found.name [ 0 ] == L'.' && ( length == 1 || ( length == 2 && found.name [ 1 ] == L'.' ) );

		if ( dots )
			continue;

		folder_entry made;

		made.name = stock::narrow ( found.name, length );
		made.folder = ( found.attributes & WIN32_ATTRIBUTE_DIRECTORY ) != 0;
		made.link = ( found.attributes & WIN32_ATTRIBUTE_REPARSE ) != 0;
		made.size = made.folder ? 0 : static_cast < int64_t > ( ( static_cast < uint64_t > ( found.size_high ) << 32 ) | found.size_low );
		made.modified = win32_time ( found.written );
		out.push ( stock::move ( made ) );

	} while ( FindNextFileW ( search, &found ) );

	uint32_t code = GetLastError ( );

	FindClose ( search );
	folder_sort ( out );

	return code == WIN32_ERROR_NO_MORE_FILES ? file_error::NONE : win32_error ( code );

}

os::file_error os::folder_temp ( stock::text& out ) {

	stock::list < wchar_t > wide;
	uint32_t room = 512;

	out = stock::text ( );

	for ( ;; ) {

		wide.resize ( static_cast < int32_t > ( room ) );

		uint32_t made = GetTempPathW ( room, wide.data ( ) );

		if ( made == 0 )
			return win32_error ( GetLastError ( ) );

		if ( made < room ) {

			out = win32_path_text ( wide.data ( ), static_cast < int32_t > ( made ) );

			return file_error::NONE;

		}

		room = made + 1;

	}

}

os::file_error os::folder_temp_make ( const char* label, stock::text& out ) {

	stock::text temp;
	file_error bad = folder_temp ( temp );

	out = stock::text ( );

	if ( bad != file_error::NONE )
		return bad;

	for ( int32_t tries = 0; tries < FOLDERS_TEMP_TRIES; tries++ ) {

		stock::writer name;
		stock::list < wchar_t > wide;

		name.add ( label ).letter ( '-' ).hex ( process_id ( ), 0 ).letter ( '-' ).hex ( file_serial.add ( 1 ), 0 ).letter ( '-' ).hex ( static_cast < uint64_t > ( clock_now ( ) ) & 0xFFFFFFu, 0 );

		stock::text made = stock::path_join ( temp, name.take ( ) );

		bad = win32_path ( made, wide );

		if ( bad != file_error::NONE )
			return bad;

		if ( CreateDirectoryW ( wide.data ( ), nullptr ) ) {

			out = made;

			return file_error::NONE;

		}

		uint32_t code = GetLastError ( );

		if ( code != WIN32_ERROR_ALREADY_EXISTS )
			return win32_error ( code );

	}

	return file_error::EXISTS;

}

os::file_error os::folder_current ( stock::text& out ) {

	stock::list < wchar_t > wide;
	uint32_t room = 512;

	out = stock::text ( );

	for ( ;; ) {

		wide.resize ( static_cast < int32_t > ( room ) );

		uint32_t made = GetCurrentDirectoryW ( room, wide.data ( ) );

		if ( made == 0 )
			return win32_error ( GetLastError ( ) );

		if ( made < room ) {

			out = win32_path_text ( wide.data ( ), static_cast < int32_t > ( made ) );

			return file_error::NONE;

		}

		room = made + 1;

	}

}

os::file_error os::folder_settings ( const char* program, stock::text& out ) {

	stock::list < wchar_t > wide;
	uint32_t room = 512;

	out = stock::text ( );

	for ( ;; ) {

		wide.resize ( static_cast < int32_t > ( room ) );

		uint32_t made = GetEnvironmentVariableW ( L"APPDATA", wide.data ( ), room );

		if ( made == 0 )
			return file_error::NOT_FOUND;

		if ( made < room ) {

			out = stock::path_join ( win32_path_text ( wide.data ( ), static_cast < int32_t > ( made ) ), program );

			return file_error::NONE;

		}

		room = made + 1;

	}

}

os::file_error os::folder_fonts ( stock::text& out ) {

	stock::list < wchar_t > wide;
	uint32_t room = 512;

	out = stock::text ( );

	for ( ;; ) {

		wide.resize ( static_cast < int32_t > ( room ) );

		uint32_t made = GetEnvironmentVariableW ( L"WINDIR", wide.data ( ), room );

		if ( made == 0 )
			return file_error::NOT_FOUND;

		if ( made < room ) {

			out = stock::path_join ( win32_path_text ( wide.data ( ), static_cast < int32_t > ( made ) ), "Fonts" );

			return file_error::NONE;

		}

		room = made + 1;

	}

}

os::file_error os::program_path ( stock::text& out ) {

	stock::list < wchar_t > wide;
	uint32_t room = 512;

	out = stock::text ( );

	for ( ;; ) {

		wide.resize ( static_cast < int32_t > ( room ) );

		uint32_t made = GetModuleFileNameW ( nullptr, wide.data ( ), room );

		if ( made == 0 )
			return win32_error ( GetLastError ( ) );

		if ( made < room ) {

			out = win32_path_text ( wide.data ( ), static_cast < int32_t > ( made ) );

			return file_error::NONE;

		}

		room *= 2;

	}

}

#elif defined ( __linux__ )

os::file_error os::folder_create ( const stock::text& path ) {

	file_error bad = linux_path ( path );
	stock::list < int32_t > missing;

	if ( bad != file_error::NONE )
		return bad;

	int32_t length = path.size ( );

	while ( length > 1 && path [ length - 1 ] == '/' )
		length--;

	auto make = [ & ] ( int32_t size ) {

		stock::text part ( path.get ( ), size );
		int64_t result = linux_call ( LINUX_CALL_MKDIRAT, LINUX_AT_HERE, part.get ( ), LINUX_FOLDER_MODE );

		if ( result != -LINUX_EEXIST )
			return result;

		linux_file_facts facts = { };

		if ( linux_failed ( linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, part.get ( ), &facts, 0 ) ) || ( facts.mode & LINUX_S_IFMT ) != LINUX_S_IFDIR )
			return static_cast < int64_t > ( -LINUX_ENOTDIR );

		return 0ll;

	};

	int64_t result = make ( length );

	while ( result == -LINUX_ENOENT ) {

		missing.push ( length );

		while ( length > 0 && path [ length - 1 ] != '/' )
			length--;

		while ( length > 1 && path [ length - 1 ] == '/' )
			length--;

		if ( length <= 0 || ( length == 1 && path [ 0 ] == '/' ) )
			return file_error::NOT_FOUND;

		result = make ( length );

	}

	for ( int32_t i = missing.count ( ) - 1; i >= 0 && result == 0; i-- )
		result = make ( missing [ i ] );

	return result == -LINUX_ENOTDIR ? file_error::NOT_FOLDER : linux_file_error ( result );

}

os::file_error os::folder_remove ( const stock::text& path ) {

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	int64_t result = linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, path.get ( ), LINUX_AT_REMOVEDIR );

	if ( result != -LINUX_ENOTDIR )
		return result == -LINUX_EEXIST ? file_error::NOT_EMPTY : linux_file_error ( result );

	file_facts facts;

	if ( linux_look ( LINUX_AT_HERE, path.get ( ), facts ) == file_error::NONE && facts.link && facts.folder )
		return linux_file_error ( linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, path.get ( ), 0 ) );

	return file_error::NOT_FOLDER;

}

os::file_error os::folder_remove_tree ( const stock::text& path ) {

	stock::list < folder_entry > entries;
	file_facts facts;
	file_error bad = linux_path ( path );

	if ( bad == file_error::NONE )
		bad = file_look ( path, facts );

	if ( bad != file_error::NONE )
		return bad;

	if ( !facts.folder )
		return file_error::NOT_FOLDER;

	if ( stock::path_normalize ( path ) == "/" )
		return file_error::DENIED;

	if ( facts.link )
		return folder_remove ( path );

	file_error first = folder_walk ( path, entries );

	for ( int32_t i = entries.count ( ) - 1; i >= 0; i-- ) {

		stock::text full = stock::path_join ( path, entries [ i ].name );

		bad = entries [ i ].folder ? folder_remove ( full ) : file_remove ( full );

		if ( bad != file_error::NONE && first == file_error::NONE )
			first = bad;

	}

	bad = folder_remove ( path );

	return first != file_error::NONE ? first : bad;

}

os::file_error os::folder_list ( const stock::text& path, stock::list < folder_entry >& out ) {

	stock::list < stock::text > names;

	out.clear ( );

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	int32_t folder = linux_folder_open ( path.get ( ), bad );

	if ( folder < 0 )
		return bad;

	bad = linux_folder_scan ( folder, names );

	for ( stock::text& name : names ) {

		file_facts facts;
		folder_entry made;

		if ( linux_look ( folder, name.get ( ), facts ) != file_error::NONE )
			continue;

		made.name = stock::move ( name );
		made.folder = facts.folder;
		made.link = facts.link;
		made.size = facts.size;
		made.modified = facts.modified;
		out.push ( stock::move ( made ) );

	}

	linux_call ( LINUX_CALL_CLOSE, folder );
	folder_sort ( out );

	return bad;

}

os::file_error os::folder_temp ( stock::text& out ) {

	stock::text given;

	out = stock::text ( "/tmp" );

	if ( environment_get ( "TMPDIR", given ) && !given.empty ( ) && given [ 0 ] == '/' && file_is_folder ( given ) ) {

		int32_t length = given.size ( );

		while ( length > 1 && given [ length - 1 ] == '/' )
			length--;

		out = stock::text ( given.get ( ), length );

	}

	return file_error::NONE;

}

os::file_error os::folder_temp_make ( const char* label, stock::text& out ) {

	stock::text temp;
	file_error bad = folder_temp ( temp );

	out = stock::text ( );

	if ( bad != file_error::NONE )
		return bad;

	for ( int32_t tries = 0; tries < FOLDERS_TEMP_TRIES; tries++ ) {

		stock::writer name;

		name.add ( label ).letter ( '-' ).hex ( process_id ( ), 0 ).letter ( '-' ).hex ( file_serial.add ( 1 ), 0 ).letter ( '-' ).hex ( static_cast < uint64_t > ( clock_now ( ) ) & 0xFFFFFFu, 0 );

		stock::text made = stock::path_join ( temp, name.take ( ) );
		int64_t result = linux_call ( LINUX_CALL_MKDIRAT, LINUX_AT_HERE, made.get ( ), LINUX_TEMP_MODE );

		if ( result == 0 ) {

			out = made;

			return file_error::NONE;

		}

		if ( result != -LINUX_EEXIST )
			return linux_file_error ( result );

	}

	return file_error::EXISTS;

}

os::file_error os::folder_current ( stock::text& out ) {

	stock::list < char > room;

	out = stock::text ( );

	for ( int32_t size = 512; size <= 1048576; size *= 2 ) {

		room.resize ( size );

		int64_t got = linux_call ( LINUX_CALL_GETCWD, room.data ( ), size );

		if ( got == -LINUX_ERANGE )
			continue;

		if ( linux_failed ( got ) )
			return linux_file_error ( got );

		out = stock::text ( room.data ( ) );

		return file_error::NONE;

	}

	return file_error::BAD_PATH;

}

os::file_error os::folder_settings ( const char* program, stock::text& out ) {

	stock::text base;

	out = stock::text ( );

	if ( environment_get ( "XDG_CONFIG_HOME", base ) && !base.empty ( ) && base [ 0 ] == '/' ) {

		out = stock::path_join ( base, program );

		return file_error::NONE;

	}

	if ( !environment_get ( "HOME", base ) || base.empty ( ) )
		return file_error::NOT_FOUND;

	out = stock::path_join ( stock::path_join ( base, ".config" ), program );

	return file_error::NONE;

}

os::file_error os::folder_fonts ( stock::text& out ) {

	out = stock::text ( "/usr/share/fonts" );

	return file_is_folder ( out ) ? file_error::NONE : file_error::NOT_FOUND;

}

os::file_error os::program_path ( stock::text& out ) {

	stock::list < char > room;

	out = stock::text ( );

	for ( int32_t size = 512; size <= 1048576; size *= 2 ) {

		room.resize ( size );

		int64_t got = linux_call ( LINUX_CALL_READLINKAT, LINUX_AT_HERE, "/proc/self/exe", room.data ( ), size );

		if ( linux_failed ( got ) )
			return linux_file_error ( got );

		if ( got < size ) {

			out = stock::text ( room.data ( ), static_cast < int32_t > ( got ) );

			return file_error::NONE;

		}

	}

	return file_error::BAD_PATH;

}

#endif