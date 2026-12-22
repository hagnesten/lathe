#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/depot/keeper/keeper.h"

#define CACHING_WAIT 250000000ll
#define CACHING_SAY_EVERY 60000000000ll
#define CACHING_ROOM_MOST 1000000
#define CACHING_USAGE "lathe cache --folder <folder> [--port n] [--public] [--room GB] [--word word]"

namespace program {

	int32_t caching_run ( const stock::list < stock::text >& arguments );

	int32_t caching_fail ( const stock::text& why );

	stock::text caching_line ( const content::keeper& of );

}