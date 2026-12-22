#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "sound/formats/wav/wav.h"

#define WAV_FEED_READ_MOST 65536
#define WAV_FEED_FORMAT_MOST 256

namespace sound {

	struct wav_feed {

		wav_format format;
		bool real = false;
		int64_t data_at = 0;
		int64_t frames = 0;
		int64_t loop_start = 0;
		int64_t loop_end = 0;
		stock::list < uint8_t > bytes;

	};

	bool wav_feed_open ( wav_feed& feed, const os::file& from, stock::text& why );

	int32_t wav_feed_read ( wav_feed& feed, const os::file& from, int64_t frame, float* const* planes, int32_t count );

}