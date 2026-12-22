#include "os/process/environment/environment.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/memory/bytes/bytes.h"

#if defined ( _WIN32 )

bool os::environment_get ( const char* name, stock::text& out ) {

	stock::list < wchar_t > wide;
	stock::list < wchar_t > value;

	stock::widen ( name, stock::length ( name ), wide );

	uint32_t needed = GetEnvironmentVariableW ( wide.data ( ), nullptr, 0 );

	out = stock::text ( );

	if ( needed == 0 )
		return false;

	value.resize ( static_cast < int32_t > ( needed ) );

	uint32_t got = GetEnvironmentVariableW ( wide.data ( ), value.data ( ), needed );

	if ( got >= needed )
		return false;

	out = stock::narrow ( value.data ( ), static_cast < int32_t > ( got ) );

	return true;

}

bool os::environment_set ( const char* name, const char* value ) {

	stock::list < wchar_t > wide;
	stock::list < wchar_t > given;

	stock::widen ( name, stock::length ( name ), wide );

	if ( !value )
		return SetEnvironmentVariableW ( wide.data ( ), nullptr ) != 0;

	stock::widen ( value, stock::length ( value ), given );

	return SetEnvironmentVariableW ( wide.data ( ), given.data ( ) ) != 0;

}

#elif defined ( __linux__ )

constinit os::linux_environment os::linux_environment_now;

bool os::environment_get ( const char* name, stock::text& out ) {

	int64_t length = linux_text_length ( name );

	out = stock::text ( );

	if ( length == 0 )
		return false;

	for ( int64_t i = 0; i < length; i++ )
		if ( name [ i ] == '=' )
			return false;

	stock::spin_hold hold ( linux_environment_now.lock );
	const char* found = nullptr;

	if ( linux_environment_now.block ) {

		for ( int64_t at = 0; at < linux_environment_now.used; at += linux_text_length ( linux_environment_now.block + at ) + 1 )
			if ( linux_environment_match ( linux_environment_now.block + at, name, length ) )
				found = linux_environment_now.block + at;

	} else {

		for ( char** each = linux_process_now.environment; each && *each; each++ )
			if ( linux_environment_match ( *each, name, length ) )
				found = *each;

	}

	if ( !found )
		return false;

	out = stock::text ( found + length + 1 );

	return true;

}

bool os::environment_set ( const char* name, const char* value ) {

	int64_t length = linux_text_length ( name );
	int64_t size = linux_text_length ( value );

	if ( length == 0 )
		return false;

	for ( int64_t i = 0; i < length; i++ )
		if ( name [ i ] == '=' )
			return false;

	stock::spin_hold hold ( linux_environment_now.lock );

	if ( !linux_environment_own ( length + size + 2 ) )
		return false;

	linux_environment& now = linux_environment_now;

	for ( int64_t at = 0; at < now.used; ) {

		int64_t entry = linux_text_length ( now.block + at ) + 1;

		if ( !linux_environment_match ( now.block + at, name, length ) ) {

			at += entry;

			continue;

		}

		stock::bytes_move ( now.block + at, now.block + at + entry, now.used - at - entry );
		now.used -= entry;

	}

	if ( !value )
		return true;

	stock::bytes_copy ( now.block + now.used, name, length );
	now.block [ now.used + length ] = '=';
	stock::bytes_copy ( now.block + now.used + length + 1, value, size );
	now.block [ now.used + length + 1 + size ] = 0;
	now.used += length + size + 2;

	return true;

}

bool os::linux_environment_match ( const char* entry, const char* name, int64_t length ) {

	for ( int64_t i = 0; i < length; i++ )
		if ( entry [ i ] != name [ i ] )
			return false;

	return entry [ length ] == '=';

}

bool os::linux_environment_own ( int64_t more ) {

	linux_environment& now = linux_environment_now;
	int64_t needed = more;

	if ( !now.block )
		for ( char** each = linux_process_now.environment; each && *each; each++ )
			needed += linux_text_length ( *each ) + 1;

	if ( now.block && now.used + more <= now.room )
		return true;

	int64_t room = ( ( now.used + needed ) * 2 + 4095 ) & ~4095ll;
	char* block = static_cast < char* > ( linux_map ( nullptr, room, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS, -1, 0 ) );

	if ( !block )
		return false;

	int64_t used = 0;

	if ( now.block ) {

		stock::bytes_copy ( block, now.block, now.used );
		used = now.used;
		linux_call ( LINUX_CALL_MUNMAP, now.block, now.room );

	} else {

		for ( char** each = linux_process_now.environment; each && *each; each++ ) {

			int64_t size = linux_text_length ( *each ) + 1;

			stock::bytes_copy ( block + used, *each, size );
			used += size;

		}

	}

	now.block = block;
	now.used = used;
	now.room = room;

	return true;

}

void os::linux_environment_copy ( stock::list < stock::text >& out ) {

	out.clear ( );

	stock::spin_hold hold ( linux_environment_now.lock );

	if ( linux_environment_now.block ) {

		for ( int64_t at = 0; at < linux_environment_now.used; at += linux_text_length ( linux_environment_now.block + at ) + 1 )
			out.push ( stock::text ( linux_environment_now.block + at ) );

	} else {

		for ( char** each = linux_process_now.environment; each && *each; each++ )
			out.push ( stock::text ( *each ) );

	}

}

#endif

bool os::environment_search ( const char* const* names, int32_t count, stock::text& out ) {

	stock::text path;

	if ( !environment_get ( "PATH", path ) )
		return false;

	char split = path.find ( ";" ) >= 0 ? ';' : ':';
	int32_t from = 0;

	for ( int32_t at = 0; at <= path.size ( ); at++ ) {

		if ( at < path.size ( ) && path [ at ] != split )
			continue;

		stock::text folder = path.part ( from, at - from );

		from = at + 1;

		for ( int32_t i = 0; i < count && !folder.empty ( ); i++ ) {

			stock::text candidate = stock::path_join ( folder, names [ i ] );

			if ( file_exists ( candidate ) && !file_is_folder ( candidate ) ) {

				out = candidate;

				return true;

			}

		}

	}

	return false;

}