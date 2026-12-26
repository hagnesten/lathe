#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/settings/defaults/defaults.h"
#include "image/picture/picture.h"

#define COOKED_BYTES_MOST 0x40000000

namespace content {

	bool pictures_fit ( const uint8_t* bytes, int64_t size );

	bool pictures_cook ( const uint8_t* bytes, int64_t size, const stock::list < settled_setting >& settled, stock::list < uint8_t >& out, stock::text& why );

	bool pictures_shrink ( image::picture& changed, int32_t largest );

	bool pictures_fill_clear ( image::picture& changed );

	bool pictures_from_heights ( image::picture& changed, float tall );

	float pictures_height ( const image::picture& from, int32_t x, int32_t y, float instead );

	void pictures_turn_green ( image::picture& changed );

}