#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"

#define PIXEL_FONT_FIRST 32
#define PIXEL_FONT_COUNT 95
#define PIXEL_FONT_ROWS 9
#define PIXEL_FONT_COLUMNS 5
#define PIXEL_FONT_UNIT 125
#define PIXEL_FONT_EM 8

namespace fonts {

	extern const char* const pixel_font_rows [ PIXEL_FONT_COUNT ] [ PIXEL_FONT_ROWS ];

	bool pixel_font_bytes ( stock::list < uint8_t >& out );

	bool pixel_font_open ( stock::list < uint8_t >& bytes, face& out );

}