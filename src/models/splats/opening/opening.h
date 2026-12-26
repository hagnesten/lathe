#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "models/splats/cloud/cloud.h"

#define OPENING_LOOK 65536

namespace models {

	bool splats_named ( const stock::text& path );

	bool splats_is ( const stock::text& path );

	bool splats_load ( const stock::text& path, splat_cloud& out, stock::text& why );

	bool splats_read ( const uint8_t* bytes, int64_t size, const stock::text& ending, splat_cloud& out, stock::text& why );

}