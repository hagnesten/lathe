#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"

#define SUBSYSTEM_WINDOWED 2u
#define SUBSYSTEM_CONSOLE 3u
#define SUBSYSTEM_HEADER_AT 0x3C
#define SUBSYSTEM_FIELD 92

namespace os {

	bool subsystem_set ( const stock::text& path, bool windowed, stock::text& why );

	int32_t subsystem_of ( const stock::text& path );

}