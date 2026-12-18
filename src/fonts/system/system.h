#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "fonts/file/face/face.h"

#define SYSTEM_TEXT_FILE "segoeui.ttf"
#define SYSTEM_STRONG_FILE "seguisb.ttf"
#define SYSTEM_ICONS_FILE "SegoeIcons.ttf"
#define SYSTEM_ICONS_OLDER_FILE "segmdl2.ttf"
#define SYSTEM_ICON_TEST 0xE710u
#define SYSTEM_CODE_FILE "consola.ttf"

namespace fonts {

	bool system_open ( const char* file, stock::list < uint8_t >& bytes, face& out );

	bool system_text ( stock::list < uint8_t >& bytes, face& out );

	bool system_icons ( stock::list < uint8_t >& bytes, face& out );

	bool system_code ( stock::list < uint8_t >& bytes, face& out );

}