#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"
#include "sound/formats/flac/frames/frames.h"

#define FLAC_FACTS_BYTES 34
#define FLAC_OGG_PREFIX 9
#define FLAC_SAMPLES_MOST 536870912ll

namespace sound {

	bool flac_is ( const uint8_t* bytes, int64_t size );

	bool flac_in_ogg ( const uint8_t* bytes, int64_t size );

	bool flac_describe ( const uint8_t* bytes, int64_t size, flac_facts& out, int64_t& body );

	bool flac_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

	bool flac_read_ogg ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

}