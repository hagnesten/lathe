#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "workshop/starter/starter.h"

#define KITS_COUNT 4

namespace workshop {

	const starter_kit& kits_at ( int32_t which );

	const starter_kit* kits_find ( const stock::text& key );

	stock::text kits_keys ( );

}