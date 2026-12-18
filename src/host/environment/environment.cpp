#include "host/environment/environment.h"
#include "host/win32/win32.h"
#include "base/utf/utf.h"

bool host::environment_get ( const char* name, base::text& out ) {

	base::list < wchar_t > wide;
	base::list < wchar_t > value;

	base::widen ( name, base::length ( name ), wide );

	uint32_t needed = GetEnvironmentVariableW ( wide.data ( ), nullptr, 0 );

	out = base::text ( );

	if ( needed == 0 )
		return false;

	value.resize ( static_cast < int32_t > ( needed ) );

	uint32_t got = GetEnvironmentVariableW ( wide.data ( ), value.data ( ), needed );

	if ( got >= needed )
		return false;

	out = base::narrow ( value.data ( ), static_cast < int32_t > ( got ) );

	return true;

}

bool host::environment_set ( const char* name, const char* value ) {

	base::list < wchar_t > wide;
	base::list < wchar_t > given;

	base::widen ( name, base::length ( name ), wide );

	if ( !value )
		return SetEnvironmentVariableW ( wide.data ( ), nullptr ) != 0;

	base::widen ( value, base::length ( value ), given );

	return SetEnvironmentVariableW ( wide.data ( ), given.data ( ) ) != 0;

}