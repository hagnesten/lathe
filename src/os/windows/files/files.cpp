#include "os/windows/files/files.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"

os::file_error os::win32_error ( uint32_t code ) {

	if ( code == 0 )
		return file_error::NONE;

	if ( code == WIN32_ERROR_FILE_NOT_FOUND || code == WIN32_ERROR_PATH_NOT_FOUND || code == WIN32_ERROR_INVALID_DRIVE || code == WIN32_ERROR_NOT_READY || code == WIN32_ERROR_BAD_NETPATH || code == WIN32_ERROR_BAD_NET_NAME )
		return file_error::NOT_FOUND;

	if ( code == WIN32_ERROR_ACCESS_DENIED || code == WIN32_ERROR_WRITE_PROTECT || code == WIN32_ERROR_PRIVILEGE_NOT_HELD || code == WIN32_ERROR_CANT_ACCESS_FILE )
		return file_error::DENIED;

	if ( code == WIN32_ERROR_FILE_EXISTS || code == WIN32_ERROR_ALREADY_EXISTS )
		return file_error::EXISTS;

	if ( code == WIN32_ERROR_SHARING_VIOLATION || code == WIN32_ERROR_LOCK_VIOLATION || code == WIN32_ERROR_BUSY || code == WIN32_ERROR_USER_MAPPED_FILE )
		return file_error::BUSY;

	if ( code == WIN32_ERROR_HANDLE_DISK_FULL || code == WIN32_ERROR_DISK_FULL || code == WIN32_ERROR_DISK_QUOTA )
		return file_error::FULL;

	if ( code == WIN32_ERROR_DIR_NOT_EMPTY )
		return file_error::NOT_EMPTY;

	if ( code == WIN32_ERROR_DIRECTORY )
		return file_error::NOT_FOLDER;

	if ( code == WIN32_ERROR_INVALID_NAME || code == WIN32_ERROR_BAD_PATHNAME || code == WIN32_ERROR_FILENAME_TOO_LONG )
		return file_error::BAD_PATH;

	if ( code == WIN32_ERROR_INVALID_PARAMETER )
		return file_error::BAD_REQUEST;

	if ( code == WIN32_ERROR_INVALID_HANDLE )
		return file_error::CLOSED;

	if ( code == WIN32_ERROR_OPERATION_ABORTED )
		return file_error::CANCELED;

	if ( code == WIN32_ERROR_NOT_ENOUGH_MEMORY || code == WIN32_ERROR_OUT_OF_MEMORY )
		return file_error::NO_MEMORY;

	return file_error::FAILED;

}

os::file_error os::win32_failure ( const wchar_t* path, uint32_t code ) {

	if ( code == WIN32_ERROR_ACCESS_DENIED ) {

		uint32_t attributes = GetFileAttributesW ( path );

		if ( attributes != WIN32_ATTRIBUTES_INVALID && ( attributes & WIN32_ATTRIBUTE_DIRECTORY ) != 0 )
			return file_error::NOT_FILE;

	}

	return win32_error ( code );

}

bool os::win32_starts ( const wchar_t* letters, int32_t count, const wchar_t* head ) {

	int32_t at = 0;

	while ( head [ at ] && at < count && letters [ at ] == head [ at ] )
		at++;

	return head [ at ] == 0;

}

int32_t os::win32_path_root ( const wchar_t* path, int32_t count ) {

	int32_t at = 0;
	int32_t parts = 0;

	if ( win32_starts ( path, count, L"\\\\?\\UNC\\" ) ) {

		at = 8;
		parts = 2;

	} else if ( win32_starts ( path, count, L"\\\\?\\" ) ) {

		at = 4;
		parts = 1;

	} else if ( win32_starts ( path, count, L"\\\\" ) ) {

		at = 2;
		parts = 2;

	} else if ( count >= 2 && path [ 1 ] == L':' ) {

		return count >= 3 && path [ 2 ] == L'\\' ? 3 : 2;

	} else {

		return count >= 1 && path [ 0 ] == L'\\' ? 1 : 0;

	}

	while ( parts > 0 && at < count )
		if ( path [ at++ ] == L'\\' )
			parts--;

	return at;

}

os::file_error os::win32_path ( const stock::text& path, stock::list < wchar_t >& out ) {

	stock::list < wchar_t > loose;
	stock::list < wchar_t > full;

	out.clear ( );

	if ( path.empty ( ) || !stock::utf8_valid ( path.get ( ), path.size ( ) ) )
		return file_error::BAD_PATH;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		if ( static_cast < uint8_t > ( path [ i ] ) < 32 )
			return file_error::BAD_PATH;

	stock::widen ( path.get ( ), path.size ( ), loose );

	for ( wchar_t& each : loose )
		if ( each == L'/' )
			each = L'\\';

	if ( win32_starts ( loose.data ( ), loose.count ( ), L"\\\\?\\" ) ) {

		out = stock::move ( loose );

	} else {

		uint32_t room = static_cast < uint32_t > ( loose.count ( ) ) + 64;

		for ( ;; ) {

			full.resize ( static_cast < int32_t > ( room ) );

			uint32_t made = GetFullPathNameW ( loose.data ( ), room, full.data ( ), nullptr );

			if ( made == 0 )
				return win32_error ( GetLastError ( ) );

			if ( made < room ) {

				full.cut ( static_cast < int32_t > ( made ) );

				break;

			}

			room = made + 1;

		}

		if ( win32_starts ( full.data ( ), full.count ( ), L"\\\\.\\" ) )
			return file_error::BAD_PATH;

		if ( win32_starts ( full.data ( ), full.count ( ), L"\\\\" ) ) {

			out.add ( L"\\\\?\\UNC\\", 8 );
			out.add ( full.data ( ) + 2, full.count ( ) - 2 );

		} else {

			out.add ( L"\\\\?\\", 4 );
			out.add ( full.data ( ), full.count ( ) );

		}

	}

	int32_t root = win32_path_root ( out.data ( ), out.count ( ) );

	while ( out.count ( ) > root && out.back ( ) == L'\\' )
		out.pop ( );

	out.push ( 0 );
	out.pop ( );

	return file_error::NONE;

}

stock::text os::win32_path_text ( const wchar_t* path, int32_t count ) {

	stock::list < wchar_t > made;
	int32_t from = 0;

	if ( win32_starts ( path, count, L"\\\\?\\UNC\\" ) ) {

		made.add ( L"//", 2 );
		from = 8;

	} else if ( win32_starts ( path, count, L"\\\\?\\" ) ) {

		from = 4;

	}

	for ( int32_t i = from; i < count; i++ )
		made.push ( path [ i ] == L'\\' ? L'/' : path [ i ] );

	while ( made.count ( ) > 1 && made.back ( ) == L'/' && made [ made.count ( ) - 2 ] != L':' )
		made.pop ( );

	return stock::narrow ( made.data ( ), made.count ( ) );

}

int64_t os::win32_time ( win32_file_time stamp ) {

	int64_t ticks = static_cast < int64_t > ( ( static_cast < uint64_t > ( stamp.high ) << 32 ) | stamp.low );

	return ( ticks - WIN32_TIME_UNIX_START ) * 100;

}