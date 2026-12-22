#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"
#include "sound/formats/mp3/frames/frames.h"
#include "sound/formats/mp3/spectrum/spectrum.h"
#include "sound/formats/mp3/synthesis/synthesis.h"

#define MP3_DELAY 529
#define MP3_SAMPLES_MOST 536870912ll
#define MP3_BACK_MOST 511
#define MP3_PACKED_MOST 65536

namespace sound {

	struct mp3_reader {

		mp3_tables tables;
		mp3_waves waves;
		mp3_spectrum spectra [ 2 ];
		mp3_voice voices [ 2 ];
		stock::list < uint8_t > packed;

	};

	struct mp3_trim {

		int32_t front = 0;
		int32_t back = 0;

	};

	bool mp3_is ( const uint8_t* bytes, int64_t size );

	int64_t mp3_skip_tags ( const uint8_t* bytes, int64_t size );

	int64_t mp3_frame_find ( const uint8_t* bytes, int64_t size, int64_t from, const mp3_frame& like, mp3_frame& out );

	bool mp3_trim_read ( const uint8_t* bytes, const mp3_frame& frame, mp3_trim& out );

	void mp3_frame_decode ( mp3_reader& reader, const uint8_t* bytes, const mp3_frame& frame, float* const* out );

	void mp3_granule_decode ( mp3_reader& reader, bit_reader& from, const mp3_frame& frame, mp3_side& side, int32_t granule );

	bool mp3_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

}