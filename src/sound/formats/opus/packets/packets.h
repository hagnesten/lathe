#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/opus/music/music.h"
#include "sound/formats/opus/speech/speech.h"

#define OPUS_PARTS_MOST 48
#define OPUS_PART_MOST 1275
#define OPUS_PACKET_MOST 5760
#define OPUS_RATE 48000
#define OPUS_LINK 240

namespace sound {

	enum class opus_mode : uint8_t {

		NONE,
		SPEECH,
		BOTH,
		MUSIC

	};

	struct opus_packet {

		opus_mode mode = opus_mode::NONE;
		int32_t end = 0;
		int32_t rate = 0;
		int32_t channels = 1;
		int32_t frame = 0;
		int32_t count = 0;
		int32_t starts [ OPUS_PARTS_MOST ] = { };
		int32_t sizes [ OPUS_PARTS_MOST ] = { };
		int32_t used = 0;

	};

	struct opus_decoder {

		opus_speech speech;
		opus_music music;
		opus_packet packet;
		opus_mode last = opus_mode::NONE;
		bool linked = false;

	};

	int32_t opus_packet_size ( const uint8_t* bytes, int32_t size, int32_t& at );

	bool opus_packet_split ( const uint8_t* bytes, int32_t size, bool inside, opus_packet& to );

	void opus_decoder_open ( opus_decoder& to, int32_t outs );

	void opus_decoder_fade ( const opus_music_plans& plans, const float* from, const float* to, float* out );

	void opus_decoder_guess ( opus_decoder& of, opus_music_plans& plans, int32_t frame, float* const* out );

	void opus_decoder_frame ( opus_decoder& of, opus_music_plans& plans, const uint8_t* bytes, int32_t size, float* const* out );

	int32_t opus_decoder_read ( opus_decoder& of, opus_music_plans& plans, const uint8_t* bytes, int32_t size, bool inside, float* const* out );

}