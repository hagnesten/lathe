#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

namespace os {

	bool schemes_register ( const char* scheme, const char* command, stock::text& why );

#if defined ( _WIN32 )

	bool schemes_write ( const stock::text& folder, const wchar_t* name, const stock::text& value );

#endif

}