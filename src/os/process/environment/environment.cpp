#include "os/process/environment/environment.h"
#include "os/windows/kernel/kernel.h"
#include "stock/strings/utf/utf.h"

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