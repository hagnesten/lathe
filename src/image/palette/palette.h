#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "image/picture/picture.h"

#define PALETTE_COLORS_MOST 256
#define PALETTE_OPAQUE 128
#define PALETTE_RED_WEIGHT 3
#define PALETTE_GREEN_WEIGHT 4
#define PALETTE_BLUE_WEIGHT 2

namespace image {

	bool palette_gather ( const picture& from, stock::list < uint32_t >& out );

	bool palette_parse ( const char* letters, stock::list < uint32_t >& out );

	stock::text palette_text ( const stock::list < uint32_t >& colors );

	int32_t palette_nearest ( const stock::list < uint32_t >& colors, int32_t red, int32_t green, int32_t blue );

	void palette_apply ( const stock::list < uint32_t >& colors, uint8_t* rgba, int64_t pixels );

	bool palette_holds ( const stock::list < uint32_t >& colors, const uint8_t* rgba, int64_t pixels );

}