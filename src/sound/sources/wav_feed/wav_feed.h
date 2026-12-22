#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "sound/formats/wav/wav.h"
#include "sound/formats/packed/packed.h"
#include "sound/sources/clip/clip.h"

#define WAV_FEED_READ_MOST 65536
#define WAV_FEED_FORMAT_MOST ( 22 + PACKED_PAIRS_MOST * 4 )

namespace sound {

	struct wav_feed {

		wav_format format;
		stock::list < uint8_t > described;
		int64_t data_at = 0;
		int64_t frames = 0;
		int64_t loop_start = 0;
		int64_t loop_end = 0;
		stock::list < uint8_t > bytes;
		clip block;
		int64_t block_at = -1;

	};

	bool wav_feed_open ( wav_feed& feed, const os::file& from, stock::text& why );

	bool wav_feed_unpack ( wav_feed& feed, const os::file& from, int64_t block );

	int32_t wav_feed_read_packed ( wav_feed& feed, const os::file& from, int64_t frame, float* const* planes, int32_t count );

	int32_t wav_feed_read ( wav_feed& feed, const os::file& from, int64_t frame, float* const* planes, int32_t count );

}