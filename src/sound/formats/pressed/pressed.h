#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"

#define PRESSED_SOUND_MARK 0x31646e732e6c746cull
#define PRESSED_SOUND_HEAD 28
#define PRESSED_SOUND_RATE_MOST 768000

namespace sound {

	bool pressed_is ( const uint8_t* bytes, int64_t size );

	void pressed_write ( const clip& from, stock::list < uint8_t >& out );

	bool pressed_read ( const uint8_t* bytes, int64_t size, clip& into, stock::text& why );

}