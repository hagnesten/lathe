#include "os/window/drop_paths/drop_paths.h"
#include "os/linux/kernel/kernel.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

int32_t os::drop_paths ( const char* letters, int32_t size, const char* host, stock::list < stock::text >& out ) {

	int32_t at = 0;

	out.clear ( );

	while ( letters && at < size && letters [ at ] != 0 ) {

		int32_t end = at;

		while ( end < size && letters [ end ] != '\n' && letters [ end ] != 0 )
			end++;

		int32_t from = at;
		int32_t to = end;

		while ( from < to && ( letters [ from ] == ' ' || letters [ from ] == '\t' || letters [ from ] == '\r' ) )
			from++;

		while ( to > from && ( letters [ to - 1 ] == ' ' || letters [ to - 1 ] == '\t' || letters [ to - 1 ] == '\r' ) )
			to--;

		stock::text path;

		if ( to > from && letters [ from ] != '#' && drop_path ( letters + from, to - from, host, path ) )
			out.push ( path );

		if ( end >= size || letters [ end ] == 0 )
			break;

		at = end + 1;

	}

	return out.count ( );

}

bool os::drop_path ( const char* line, int32_t size, const char* host, stock::text& out ) {

	int32_t at = 5;
	stock::writer made;

	out = stock::text ( );

	if ( !line || size < 6 || !drop_same ( line, 5, "file:" ) )
		return false;

	if ( at + 1 < size && line [ at ] == '/' && line [ at + 1 ] == '/' ) {

		int32_t start = at + 2;
		int32_t end = start;

		while ( end < size && line [ end ] != '/' )
			end++;

		int32_t length = end - start;
		bool local = length == 0 || drop_same ( line + start, length, "localhost" ) || ( host && host [ 0 ] && drop_same ( line + start, length, host ) );

		if ( !local || end >= size )
			return false;

		at = end;

	} else if ( line [ at ] != '/' ) {

		return false;

	}

	for ( ; at < size; at++ ) {

		char letter = line [ at ];

		if ( letter == '?' || letter == '#' )
			break;

		if ( letter != '%' ) {

			made.letter ( letter );

			continue;

		}

		if ( at + 2 >= size )
			return false;

		int32_t high = drop_hex ( line [ at + 1 ] );
		int32_t low = drop_hex ( line [ at + 2 ] );

		if ( high < 0 || low < 0 || ( high == 0 && low == 0 ) )
			return false;

		made.letter ( static_cast < char > ( high * 16 + low ) );
		at += 2;

	}

	out = stock::text ( made.get ( ), made.size ( ) );

	return out.size ( ) > 0 && out [ 0 ] == '/';

}

bool os::drop_same ( const char* one, int32_t size, const char* other ) {

	for ( int32_t i = 0; i < size; i++ ) {

		char first = one [ i ];
		char second = other [ i ];

		if ( second == 0 )
			return false;

		first = first >= 'A' && first <= 'Z' ? static_cast < char > ( first + 32 ) : first;
		second = second >= 'A' && second <= 'Z' ? static_cast < char > ( second + 32 ) : second;

		if ( first != second )
			return false;

	}

	return other [ size ] == 0;

}

int32_t os::drop_hex ( char letter ) {

	if ( letter >= '0' && letter <= '9' )
		return letter - '0';

	if ( letter >= 'a' && letter <= 'f' )
		return letter - 'a' + 10;

	if ( letter >= 'A' && letter <= 'F' )
		return letter - 'A' + 10;

	return -1;

}

#if defined ( _WIN32 )

bool os::drop_host ( char* out, int32_t room ) {

	if ( out && room > 0 )
		out [ 0 ] = 0;

	return false;

}

#elif defined ( __linux__ )

bool os::drop_host ( char* out, int32_t room ) {

	char facts [ DROP_PATHS_HOST_ROOM * 6 ] = { };

	if ( !out || room <= 0 )
		return false;

	out [ 0 ] = 0;

	if ( linux_failed ( linux_call ( LINUX_CALL_UNAME, facts ) ) )
		return false;

	int32_t size = 0;

	while ( size < DROP_PATHS_HOST_ROOM - 1 && size < room - 1 && facts [ DROP_PATHS_HOST_ROOM + size ] != 0 ) {

		out [ size ] = facts [ DROP_PATHS_HOST_ROOM + size ];
		size++;

	}

	out [ size ] = 0;

	return size > 0;

}

#endif