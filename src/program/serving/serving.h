#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define SERVING_CHUNK 65536
#define SERVING_LINE_MOST 16777216

namespace program {

	int32_t serving_run ( const stock::list < stock::text >& arguments );

}