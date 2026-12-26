#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sound/sources/clip/clip.h"
#include "sound/formats/opus/packets/packets.h"

#define OPUS_HEAD 19
#define OPUS_SURROUND 8
#define OPUS_LOUDEST 2.0f

namespace sound {

	struct opus_layout {

		int32_t channels = 0;
		int32_t skip = 0;
		float gain = 1.0f;
		int32_t family = 0;
		int32_t streams = 1;
		int32_t pairs = 0;
		uint8_t places [ CLIP_CHANNELS_MOST ] = { };

	};

	struct opus_reading {

		opus_layout layout;
		opus_music_plans plans;
		stock::list < opus_decoder > decoders;
		stock::list < stock::list < float > > parts;
		stock::list < stock::list < float > > planes;
		int64_t frames = 0;

	};

	bool opus_is ( const uint8_t* bytes, int64_t size );

	bool opus_head ( const uint8_t* bytes, int64_t size, opus_layout& to, stock::text& why );

	void opus_restart ( opus_reading& to );

	bool opus_start ( opus_reading& to, const uint8_t* head, int64_t size, stock::text& why );

	int32_t opus_next ( opus_reading& of, const uint8_t* bytes, int32_t size );

	bool opus_read ( const uint8_t* bytes, int64_t size, clip& out, stock::text& why );

}