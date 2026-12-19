#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"

namespace sound {

	bool reading_clip ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

	bool reading_known ( const stock::text& path );

}