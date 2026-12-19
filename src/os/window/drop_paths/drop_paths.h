#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define DROP_PATHS_KIND "text/uri-list"
#define DROP_PATHS_HOST_ROOM 65

namespace os {

	int32_t drop_paths ( const char* letters, int32_t size, const char* host, stock::list < stock::text >& out );

	bool drop_path ( const char* line, int32_t size, const char* host, stock::text& out );

	bool drop_same ( const char* one, int32_t size, const char* other );

	int32_t drop_hex ( char letter );

	bool drop_host ( char* out, int32_t room );

}